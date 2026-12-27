"""Hand off reviewed Word evidence to the tag workflow. Uses gh and PowerShell 7."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys
from tempfile import TemporaryDirectory
import zipfile

ROOT = Path(__file__).resolve().parents[1]
API = 'repos/{owner}/{repo}/releases'
SUMMARY = 'release-candidate-checks/report/summary.json'
GATE = 'word-visual-release-gate/report/gate_summary.json'
STANDARD = ('document', 'fixed_grid', 'section_page_setup', 'page_number_fields')
BUILD = ('msvc-install', 'visual-validation-gallery')
WORD = 'release-evidence'


def require(condition, message):
    if not condition:
        raise ValueError(message)


def output(*args):
    return subprocess.check_output(args, cwd=ROOT).decode('utf-8-sig').strip()


def run(*args):
    subprocess.run(args, cwd=ROOT, check=True)


def tag_name():
    cmake = (ROOT / 'CMakeLists.txt').read_text(encoding='utf-8')
    version = re.search(r'project\(\s*FeatherDoc\s+VERSION\s+(\d+\.\d+\.\d+)\s', cmake)
    require(version, 'Cannot read the FeatherDoc version')
    return 'v' + version[1]


def check_ref(tag, commit):
    require(os.environ.get('GITHUB_REF') == 'refs/tags/' + tag,
            f'Run on tag {tag} matching CMake. Use Release Refresh for a branch preview.')
    require(output('git', 'rev-parse', f'refs/tags/{tag}^{{commit}}') == commit,
            'Tag does not match checkout')
    run('git', 'merge-base', '--is-ancestor', commit, 'origin/master')


def check_review(summary, gate, tag, commit):
    require(summary['schema'] == 'featherdoc.release_candidate_summary'
            and summary.get('source_commit') == commit and summary['release_version'] == tag[1:],
            'Word evidence must come from this version and clean source commit')
    require(summary['release_blocker_count'] == 0 and not summary['release_blockers']
            and summary['steps']['visual_gate']['status'] == 'completed', 'Incomplete release gate')
    for report in (summary, gate):
        require(report['execution_status'] == report['visual_verdict'] == 'pass',
                'Word execution and visual verdict must both pass')
    review = gate['manual_review']
    require(review['consolidated_verdict'] == 'pass', 'Missing consolidated Word approval')
    tasks = review['tasks']
    items = [tasks[key] for key in STANDARD]
    curated = tasks.get('curated_visual_regressions') or []
    counts = gate['review_task_summary']
    require(counts['standard_count'] == len(STANDARD) and counts['curated_count'] == len(curated)
            and counts['total_count'] == len(items) + len(curated), 'Incomplete Word task list')
    reviews = items + curated
    require(len({item['task_id'] for item in reviews}) == len(reviews), 'Duplicate Word review task')
    for item in reviews:
        require(item['status'] == 'reviewed' and item['verdict'] == 'pass' and
                all(item.get(k, '').strip() for k in ('review_method', 'review_result_path', 'final_review_path')),
                'Missing review metadata or unapproved Word task')


def digest(data):
    return 'sha256:' + hashlib.sha256(data).hexdigest()


def asset_name(tag, role):
    return f'FeatherDoc-{tag}-{role}.zip'


def audit(path):
    run('pwsh', '-NoProfile', '-NonInteractive', '-File', 'scripts/assert_release_material_safety.ps1',
        '-Path', path)


def audit_zip(path, role, tag, commit=None):
    # Never extract remote filenames. Give only audited text formats to the safety checker.
    with zipfile.ZipFile(path) as archive, TemporaryDirectory() as tmp:
        files = [i for i in archive.infolist() if not i.is_dir()]
        require(files and len(files) <= 5000 and sum(i.file_size for i in files) <= 512 * 1024**2,
                'Unexpected asset size')
        seen = set()
        for i, entry in enumerate(files):
            name = entry.filename
            require(not re.search(r'[:\\]|(^|/)\.{0,2}(/|$)', name) and name.casefold() not in seen,
                    'Ambiguous ZIP member')
            seen.add(name.casefold())
            suffix = Path(name).suffix.lower()
            require(suffix not in ('.ttf', '.ttc', '.otf'), 'Bundled font in release')
            if role == WORD:
                require(suffix in ('.md', '.json', '.png'), 'Unexpected Word evidence file')
            if suffix in ('.md', '.json'):
                data = archive.read(entry)
                if role == WORD:
                    require(not re.search(rb'(?i)review_note"\s*:|review note:|[A-Z]:[\\/]Users[\\/]', data),
                            'Private review material in evidence')
                # Preserve known document names for the per-file rules in the material audit.
                leaf = Path(name).name
                if leaf not in ('summary.json', 'final_review.md', 'START_HERE.md', 'ARTIFACT_GUIDE.md',
                                'REVIEWER_CHECKLIST.md', 'release_body.zh-CN.md', 'gate_summary.json'):
                    leaf = 'report' + suffix
                target = Path(tmp) / str(i) / leaf
                target.parent.mkdir()
                target.write_bytes(data)
        require(archive.testzip() is None, 'ZIP checksum failure')
        if role == WORD:
            for category in ('smoke', 'fixed-grid', 'section-page-setup'):
                require(any(n.startswith(f'word-visual-release-gate/{category}/') and n.endswith('.png')
                            for n in seen), f'Missing {category} screenshots')
            check_review(json.loads(archive.read(SUMMARY)), json.loads(archive.read(GATE)), tag, commit)
        elif role == BUILD[0]:
            roots = {f.filename.split('/')[0] for f in files}
            require(len(roots) == 1, 'Unexpected install prefix')
            prefix = roots.pop() + '/'
            for name in ('bin/featherdoc_cli.exe', 'lib/FeatherDoc.lib', 'lib/cmake/FeatherDoc/FeatherDocConfig.cmake'):
                require(archive.getinfo(prefix + name).file_size, f'Empty {name}')
            config = archive.read(prefix + 'lib/cmake/FeatherDoc/FeatherDocConfigVersion.cmake')
            require(f'set(PACKAGE_VERSION "{tag[1:]}")'.encode() in config, 'Wrong SDK version')
        else:
            require(all(n.startswith('visual-validation/') and n.endswith('.png') for n in seen),
                    'Unexpected gallery file')
        if any(Path(tmp).iterdir()):
            audit(tmp)
    print('Verified', path.name, digest(path.read_bytes()))


def build_files(folder, tag):
    result = []
    for role in BUILD:
        matches = list(folder.rglob(asset_name(tag, role)))
        require(len(matches) == 1, f'Need exactly one {role} ZIP')
        audit_zip(matches[0], role, tag)
        result.append(matches[0])
    return result


def read_release(tag):
    rid = output('gh', 'release', 'view', tag, '--json', 'databaseId', '--jq', '.databaseId')
    require(rid.isdigit(), 'Missing release ID')
    return json.loads(output('gh', 'api', f'{API}/{rid}'))


def check_draft(release, tag, commit):
    require(release['draft'] and not release['prerelease'] and release['tag_name'] == tag
            and release['target_commitish'] == commit, 'Expected an unpublished draft for this exact commit')
    require(release['body'].strip(), 'Empty release notes')
    assets = {a['name']: a for a in release['assets']}
    require(len(assets) == len(release['assets']) and set(assets) <= {asset_name(tag, k) for k in (*BUILD, WORD)},
            'Unexpected draft assets')
    return assets


def verify_asset(asset, data):
    require(asset['state'] == 'uploaded' and asset['size'] == len(data) and asset['digest'] == digest(data),
            f"Upload mismatch for {asset['name']}")


def prepare(tag, commit, summary, notes, push):
    require(not output('git', 'status', '--porcelain', '--untracked-files=no'), 'Dirty checkout')
    remote = output('git', 'ls-remote', 'origin', 'refs/heads/master', 'refs/tags/' + tag).splitlines()
    require(len(remote) == 1 and remote[0].split() == [commit, 'refs/heads/master'],
            'Prepare on the remote master tip before pushing the tag')
    require(notes.suffix.lower() == '.md', 'Provide Markdown release notes')
    body = notes.read_text(encoding='utf-8-sig').strip()
    require(body, 'Empty notes')
    audit(notes)
    with TemporaryDirectory() as tmp:
        run('pwsh', '-NoProfile', '-NonInteractive', '-File', 'scripts/package_release_assets.ps1',
            '-EvidenceOnly', '-SummaryJson', summary, '-OutputRoot', tmp)
        archive = Path(tmp) / tag / asset_name(tag, WORD)
        audit_zip(archive, WORD, tag, commit)
        # gh creates only a draft. Do not replace files or edit an existing release.
        run('gh', 'release', 'create', tag, str(archive), '--draft', '--target', commit,
            '--title', 'FeatherDoc ' + tag, '--notes-file', notes)
        draft = read_release(tag)
        assets = check_draft(draft, tag, commit)
        verify_asset(assets[archive.name], archive.read_bytes())
        require(draft['body'].replace('\r\n', '\n').strip() == body, 'Release notes changed in transit')
    if push:
        run('git', 'push', 'origin', f'{commit}:refs/tags/{tag}')
    else:
        print(f'Draft verified. To start Actions: git push origin {commit}:refs/tags/{tag}')


def publish(folder, tag, commit):
    check_ref(tag, commit)
    draft = read_release(tag)
    if not draft['draft']:
        require(draft['tag_name'] == tag and not draft['prerelease'], 'Unexpected existing release')
        print('Already published, no changes:', draft['html_url'])
        return
    assets = check_draft(draft, tag, commit)
    name = asset_name(tag, WORD)
    require(name in assets, 'Missing independent Word evidence. CI previews cannot authorize publication.')
    evidence = assets[name]
    require(0 < evidence['size'] <= 128 * 1024**2, 'Unexpected Word evidence size')
    data = subprocess.check_output(['gh', 'api', f"{API}/assets/{evidence['id']}",
                                    '-H', 'Accept: application/octet-stream'], cwd=ROOT)
    verify_asset(evidence, data)
    with TemporaryDirectory() as tmp:
        notes = Path(tmp) / 'release.md'
        notes.write_text(draft['body'], encoding='utf-8')
        audit(notes)
        archive = Path(tmp) / name
        archive.write_bytes(data)
        audit_zip(archive, WORD, tag, commit)
    files = build_files(folder, tag)
    for path in files:
        if path.name in assets:
            verify_asset(assets[path.name], path.read_bytes())
        else:
            run('gh', 'release', 'upload', tag, path)
    fresh = read_release(tag)
    assets = check_draft(fresh, tag, commit)
    require(all(fresh[k] == draft[k] for k in ('id', 'name', 'body')), 'Draft changed during publication')
    verify_asset(assets[name], data)
    for path in files:
        verify_asset(assets[path.name], path.read_bytes())
    remote = output('gh', 'api', 'repos/{owner}/{repo}/commits/' + tag, '--jq', '.sha')
    require(remote == commit, 'Remote tag moved')
    published = json.loads(output('gh', 'api', '--method', 'PATCH', f"{API}/{draft['id']}", '-F', 'draft=false'))
    require(not published['draft'] and not published['prerelease'], 'Draft did not become a stable release')
    print(published['html_url'])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    commands = parser.add_subparsers(dest='command', required=True)
    stage = commands.add_parser('prepare', help='Upload only audited Word evidence and release notes to a new draft')
    stage.add_argument('--summary', type=Path, default=Path('output/release-candidate-checks/report/summary.json'))
    stage.add_argument('--notes', type=Path, required=True)
    stage.add_argument('--push-tag', action='store_true')
    commands.add_parser('check-ref')
    for command in ('check-build', 'publish'):
        commands.add_parser(command).add_argument('folder', type=Path)
    args = parser.parse_args()
    tag = tag_name()
    commit = output('git', 'rev-parse', 'HEAD')
    if args.command == 'prepare':
        prepare(tag, commit, args.summary.resolve(), args.notes.resolve(), args.push_tag)
    elif args.command == 'check-ref':
        check_ref(tag, commit)
    elif args.command == 'check-build':
        build_files(args.folder, tag)
    else:
        publish(args.folder.resolve(), tag, commit)


if __name__ == '__main__':
    try:
        main()
    except (KeyError, ValueError, OSError, zipfile.BadZipFile, subprocess.CalledProcessError) as error:
        sys.exit(f'Release stopped: {error}')
