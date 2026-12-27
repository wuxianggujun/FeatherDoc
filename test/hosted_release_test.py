"""Offline regression tests. No repository, GitHub account or Word installation needed."""
import copy
import json
import os
from pathlib import Path
import sys
import tempfile
import unittest
from unittest.mock import patch
from zipfile import ZipFile

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'scripts'))
import hosted_release as release

TAG = 'v2.0.0'
SHA = '1' * 40


def asset(name, data):
    return dict(name=name, state='uploaded', size=len(data), digest=release.digest(data), id=73)


class HostedRelease(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.summary = dict(schema='featherdoc.release_candidate_summary', source_commit=SHA,
                            release_version=TAG[1:], release_blocker_count=0, release_blockers=[],
                            execution_status='pass', visual_verdict='pass',
                            steps={'visual_gate': {'status': 'completed'}})
        self.tasks = {name: dict(task_id=name, status='reviewed', verdict='pass', review_method='screenshots',
                                 review_result_path='review_result.json', final_review_path='review.md')
                      for name in release.STANDARD}
        self.gate = dict(execution_status='pass', visual_verdict='pass',
                         review_task_summary=dict(standard_count=4, curated_count=0, total_count=4),
                         manual_review=dict(consolidated_verdict='pass', tasks=self.tasks))
        self.word = self.root / release.asset_name(TAG, release.WORD)
        self.draft = dict(id=42, draft=True, tag_name=TAG, target_commitish=SHA, prerelease=False,
                          name='FeatherDoc ' + TAG, body='中文发布说明', assets=[], html_url='release')

    def write_word(self):
        with ZipFile(self.word, 'w') as z:
            z.writestr(release.SUMMARY, json.dumps(self.summary))
            z.writestr(release.GATE, json.dumps(self.gate))
            for category in ('smoke', 'fixed-grid', 'section-page-setup'):
                z.writestr(f'word-visual-release-gate/{category}/evidence/page.png', b'fixture')
        self.draft['assets'] = [asset(self.word.name, self.word.read_bytes())]

    def test_review(self):
        release.check_review(self.summary, self.gate, TAG, SHA)
        for target, key, value in (
                (self.summary, 'source_commit', '2' * 40), (self.summary, 'release_version', '1.0.0'),
                (self.summary, 'release_blockers', ['blocked']), (self.summary, 'visual_verdict', 'pending'),
                (self.summary['steps']['visual_gate'], 'status', 'skipped'),
                (self.gate, 'execution_status', 'fail'), (self.tasks['document'], 'review_method', ''),
                (self.tasks['page_number_fields'], 'verdict', 'fail'),
                (self.gate['review_task_summary'], 'curated_count', 1)):
            with self.subTest(key=key), patch.dict(target, {key: value}), self.assertRaises(ValueError):
                release.check_review(self.summary, self.gate, TAG, SHA)

    def test_bad_refs(self):
        for ref in ('refs/heads/master', 'refs/tags/v2.0.1', 'refs/tags/v2.0.0-rc.1'):
            with patch.dict(os.environ, GITHUB_REF=ref), self.assertRaises(ValueError):
                release.check_ref(TAG, SHA)

    def test_draft_constraints(self):
        for change in (dict(draft=False), dict(target_commitish='master'), dict(prerelease=True),
                       dict(tag_name='v1.0.0'), dict(assets=[{'name': 'private.txt'}])):
            with self.assertRaises(ValueError):
                release.check_draft({**self.draft, **change}, TAG, SHA)

    def test_private_or_invalid_member(self):
        for name, data in (('notes.md', b'Review note: private'), ('../report.md', b'unsafe'),
                           ('review.json', b'{"review_note":"private"}'), ('font.ttf', b'font')):
            self.write_word()
            with ZipFile(self.word, 'a') as z:
                z.writestr(name, data)
            with self.assertRaises(ValueError):
                release.audit_zip(self.word, release.WORD, TAG, SHA)

    def test_missing_evidence_and_public_rerun(self):
        with patch.object(release, 'check_ref'), patch.object(release, 'read_release', return_value=self.draft), \
                patch.object(release, 'run') as write:
            with self.assertRaisesRegex(ValueError, 'Missing independent'):
                release.publish(self.root, TAG, SHA)
            self.draft['draft'] = False
            release.publish(self.root, TAG, SHA)
            write.assert_not_called()

    def test_resume_partial_upload(self):
        self.write_word()
        files = [self.root / release.asset_name(TAG, k) for k in release.BUILD]
        for p in files:
            p.write_bytes(p.name.encode())
        self.draft['assets'].append(asset(files[0].name, files[0].read_bytes()))
        final = copy.deepcopy(self.draft)
        final['assets'].append(asset(files[1].name, files[1].read_bytes()))
        with patch.object(release, 'check_ref'), patch.object(release, 'audit'), \
                patch.object(release, 'read_release', side_effect=[self.draft, final]), \
                patch.object(release.subprocess, 'check_output', return_value=self.word.read_bytes()), \
                patch.object(release, 'build_files', return_value=files), patch.object(release, 'run') as write, \
                patch.object(release, 'output', side_effect=[SHA,
                             json.dumps({**final, 'draft': False})]) as api:
            release.publish(self.root, TAG, SHA)
            write.assert_called_once_with('gh', 'release', 'upload', TAG, files[1])
            self.assertIn('draft=false', api.call_args.args)
        with self.assertRaises(ValueError):
            release.verify_asset(final['assets'][0], b'changed')


if __name__ == '__main__':
    unittest.main()
