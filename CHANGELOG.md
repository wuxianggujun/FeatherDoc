# Changelog

All notable FeatherDoc changes should be recorded in this file.

This project follows a pragmatic `MAJOR.MINOR.PATCH` release model oriented
around clear API behavior, MSVC buildability, diagnostics quality, and core-path
performance.

## [Unreleased]

### Added

- A bilingual quotation template, a C++ bookmark-filling example and Word renderings in both documentation languages.
- Hosted Windows release builds on version tags, with commit-bound Word evidence, asset digest checks and a read-only preview workflow.

### Fixed

- Read GitHub CLI release notes as UTF-8 when verifying non-ASCII text on Windows.

## [1.14.0] - 2026-12-27

### Changed

- Rebuild applications and libraries that link against FeatherDoc when upgrading
  from 1.13.x. The shared library ABI is now 1.14 for both Core and PDF.
- Move the experimental PDF libraries, public headers and dependency providers
  into the standalone `pdf/` project. Writer and importer remain off by default.
  Installing either library or a PDF-enabled CLI now requires an explicit
  `cmake --install <build> --component FeatherDocPdf`. Existing explicit
  `FeatherDoc` component requests continue to work with the separate package.
- Download PDFio only when explicitly enabled with `FEATHERDOC_FETCH_PDFIO`.
- Verify the Linux shared library and installed CMake package against the
  configured major and minor version. Run macOS CI on Intel while Apple
  Silicon capacity is limited, with ARM64 available by manual dispatch.

### Fixed

- Keep decimal lists and bullets distinct in Microsoft Word by writing all
  numbering definitions before their instances in the DOCX numbering part.
- Resolve the thread dependency of HarfBuzz CMake exports and locate an
  unexported subset library alongside HarfBuzz for PDF builds and installed
  static consumers.
- Replace multiple template fields in a single Word run and preserve the
  document when a content-control batch fails. Prevent image extraction from
  replacing the source DOCX or an existing image.
- Read PDF ActualText from the correct page, preserve supplementary Unicode
  characters and keep repeated text in separate marked spans. Preserve an
  open DOCX when PDF import fails.
- Preserve existing PDF output on write failure, isolate temporary images
  across conversions and reject conflicting CLI input, output and summary paths.
- Select the matching PDF runtime DLLs for each Windows build configuration.
- Load PDF font data in bulk and avoid a redundant copy during text shaping.
- Protect shared FreeType faces during concurrent PDF font lookup and text measurement.
- Refresh PDF glyph coverage and text metrics when a font's size or modification
  time changes. Retry missing or invalid fonts and retain at most 16 faces per cache.
- Discard rejected HarfBuzz font data so a repaired file can be shaped again
  even when its size and timestamp are preserved.
- Preserve spaces stored in a separate Word text node when opening, editing
  and saving a DOCX. Paragraph tab stops no longer appear as extra characters
  in extracted text.
- Write tabs and line breaks as Word elements in plain text, notes, revisions
  and field results. Read them back in complex field results as well.
- Respect `VSINSTALLDIR` and query `vswhere` when finding the x64 MSVC tools
  for template checks on Windows, including custom installation directories.
- Preserve nested render bindings as JSON objects in template smoke reports
  and when syncing visual review results.

### Added

- Add a standalone CMake example that creates and reopens a DOCX using the
  installed package, plus an optional Qt 6 example for a Chinese report.
  Both getting-started guides include the same source files as the examples.

## [1.13.4] - 2026-08-27

### Changed

- Keep the Windows/MSVC release-candidate install smoke path UTF-8 clean when
  ``vcvars`` changes the active console code page. The nested PowerShell
  process now restores CP65001 before emitting Unicode consumer-document paths,
  with a regression test covering Chinese, Japanese, and emoji filenames.
- Make `record_word_visual_review_result.ps1` recover missing evidence metadata
  from the prepared task manifest, while preserving explicit-path validation.
  Older review tasks can now be signed off without manually editing their JSON,
  and the recorder regression suite covers this compatibility path.
- Give heavyweight release-governance PowerShell fixtures explicit CTest timeout
  budgets. The release-candidate visual verdict checks now allow 180 seconds,
  while release blocker rollup and project-template manifest checks allow 120
  seconds, preventing cold-start or resource-contention false failures without
  weakening their assertions.
- Correct the final Word visual fixtures for anchored images: the header image
  now uses page-relative coordinates in the page's top-right area, while the
  floating-image z-order pair remains overlapped below the retained explanatory
  text. These changes preserve the intended anchor, wrapping, overlap, and
  z-order assertions without allowing the fixtures themselves to obscure body
  content.
- Complete the final Word table-structure transaction milestone with
  ``Table::append_row()``. Existing-table and exhausted-iterator paths now share
  rollback validation for the unpublished row/cells and staged ``w:tblPr`` /
  ``w:tblGrid`` layout, preserve existing XML handles, reject duplicate or
  malformed geometry atomically, and rethrow structural ``std::bad_alloc`` after
  rollback. The table-level insert/clone/remove and document/template append
  entry points were reviewed without expanding the mutation scope. FeatherDoc
  now enters Word-only maintenance mode; PDF remains experimental opt-in and is
  limited to necessary maintenance.
- Keep the POSIX non-regular image-file regression effective when CTest runs
  from a mounted filesystem such as WSL DrvFS by creating its FIFO fixture on
  the native temporary filesystem.
- ``TableCell::unmerge_right()``, ``TableCell::unmerge_down()``,
  ``TableCell::insert_cell_before()``, ``TableCell::insert_cell_after()``,
  ``TableCell::remove()``, ``TableCell::merge_right()``,
  ``TableCell::merge_down()``,
  ``TableRow::remove()``, ``TableRow::insert_row_before()``,
  ``TableRow::insert_row_after()``, and ``TableRow::append_cell()`` now enforce
  their structural transaction
  boundaries. Horizontal unmerge stages the anchor properties, inserted cells,
  and fixed-layout width updates before publication; vertical unmerge stages
  the complete ``w:vMerge`` chain. Row removal rejects malformed table geometry
  before mutation and validates every vertical-merge promotion before retiring
  the removed row and replaced contents. Row insertion and column insertion
  remove unpublished clones when deep copying or clearing cell bodies fails.
  Column insertion also stages all row cells, fixed-layout ``w:tcPr`` updates,
  ``w:tblPr``, and ``w:tblGrid`` before retiring original property subtrees.
  Column removal rejects malformed geometry and validates every target cell,
  surviving wrapper target, and staged property/grid parent relationship before
  batch-retiring the removed cells and original layout subtrees.
  Horizontal merge additionally rejects malformed or duplicate cell-property
  and grid-span geometry, then validates the anchor, removed sibling cells, and
  every staged fixed-layout replacement before the same allocation-free
  publication boundary. Vertical merge preserves its zero-row no-op, rejects
  malformed or duplicate cell-property, grid-span, and vertical-merge geometry,
  and validates the existing continuation chain, new targets, and every staged
  ``w:vMerge`` before retiring target contents or original properties.
  Pre-publication failures restore the original XML and inserted-node state,
  while structural ``std::bad_alloc`` failures roll back and preserve the
  existing exception contract. The focused Windows/MSVC structure and
  XML-handle tests pass for this checkpoint. Cell append additionally rejects
  duplicate table, grid, cell-property, and grid-span geometry before adding an
  unpublished cell or row, validates and retires the staged table layout before
  its allocation-free commit, and preserves existing table/row/cell/text
  handles on success or rejection.
- Make the table-cell property PugiXML allocation-failure fixtures reserve a
  large target ``w:tcPr`` value. The fail-Nth sweeps now exercise an actual
  PugiXML page allocation on Clang instead of failing their baseline when an
  existing parser page has enough spare capacity for a small property clone.
- ``Document`` move operations now use library-defined handle-invalidation
  semantics while preserving the 1.13 object layout and the existing
  ``noexcept`` move-construction and move-assignment traits. The additional
  relationship and validation state is stored in a sidecar owned through the
  existing opaque handle-lifetime state, so this fix does not require binary
  consumers to rebuild solely because of a ``Document`` layout change.
- CLI paragraph, header, and footer inspection now consumes the already loaded
  ``Document`` snapshot instead of reopening and reparsing the DOCX archive.
  ``paragraph_inspection_options`` lets callers explicitly skip lazy numbering
  metadata when only the in-memory paragraph snapshot is required. The new
  option-taking entry points use the distinct ``*_with_options`` names, keeping
  the original member-function names unambiguous for existing source that takes
  their addresses.
- ``archive_limits`` remains the original five-field public aggregate: entry
  count, XML-part bytes, binary-part bytes, total uncompressed bytes, and
  compression ratio. The 64 MiB central-directory, 511-byte physical entry-name,
  and 8 MiB total entry-name limits are fixed internal safety defaults, avoiding
  a public aggregate or ``Document`` layout change.
- External-image metadata, type, open, and limit failures now have dedicated
  ``document_errc`` values. The new enumerators are appended after all existing
  values, preserving their numeric values and the v1.13 binary calling contract.
- Allocation-failure tests now build as dedicated opt-in executables instead of
  sharing ordinary regression binaries. Windows builds reject allocation-fault,
  sanitizer, and fuzz configurations; their regular CTest commands disable
  debugger breaks so an unexpected assertion is reported as a test failure
  rather than an interactive dialog. Fault injection remains available on
  Linux/WSL through ``FEATHERDOC_BUILD_ALLOCATION_FAILURE_TESTS=ON``.
  ZIP/finalize/sync failure cases are excluded from ordinary Windows binaries,
  and the Windows-only locked-target replacement scenario now requires the
  explicit ``FEATHERDOC_BUILD_WINDOWS_FAULT_INJECTION_TESTS=ON`` opt-in.
- Read-only ZIP handles and ``zip_entry_read`` buffers now use RAII throughout
  eager open, lazy part loading, image/template access, and save-time source
  verification. A ``std::bad_alloc`` therefore cannot leak an archive or entry
  buffer. ``save_as()`` also owns its temporary stream, ZIP writer, and sibling
  temporary path as one transaction: allocation failure is reported as
  ``std::errc::not_enough_memory``, the original target remains unchanged before
  replacement, temporary files are removed, and the same ``Document`` can be
  retried. Parent-directory state and post-replacement diagnostics are prepared
  without a fallible allocation after publication, preventing a successful
  replacement from being misreported as OOM. Linux/WSL fail-Nth coverage checks
  every standard-allocation point observed in this save path.
- ``save_as()`` now decides whether it replaces the opened source by resolving
  the actual directory-entry name. Windows respects per-directory case
  sensitivity and expands case, 8.3, and Win32 aliases without conflating
  distinct hard-link names; POSIX resolves symlinked parent directories while
  likewise keeping hard-link entries separate. Source-consistency checks and
  snapshot refreshes therefore follow the pathname that atomic replacement
  actually publishes.
- Windows multi-config generators now create one runtime-DLL copy script per
  configuration, preventing Debug, Release, RelWithDebInfo, and MinSizeRel from
  trying to generate different content at the same path.
- Resolve core transitional WordprocessingML parts by expanded QName and
  atomically canonicalize default, alternate, and valid UTF-8 prefixes (including
  Chinese prefixes) to the internal ``w:`` spelling. Normal saves always
  reserialize the main document and active header/footer parts; clean lazy
  singleton parts remain byte-copyable, while dirty ones serialize canonically.
  Wrong explicit ``xmlns:w`` bindings, malformed/unbound QNames, duplicate
  expanded attributes, and bounded-traversal failures now fail closed. A wrong
  main root is rejected by strict mode or diagnosed by tolerant mode; eager
  header/footer roots fail both modes, and lazy singleton roots fail on first
  access. ``commentsExtended`` remains outside this canonicalizer.
  Allocation failures return ``std::errc::not_enough_memory`` without trying to
  allocate another detail or entry-name string while handling the error.

### Security

- Treat tolerant DOCX loading as an inspection and explicit-repair workflow,
  not as permission to edit through malformed relationship parts. When an
  existing document, header, or footer ``.rels`` part has an invalid root,
  child namespace, required relationship attribute, duplicate identifier, or
  ``TargetMode``, relationship-dependent mutations now fail closed with
  ``invalid_package_structure`` instead of replacing or extending the invalid
  relationship tree. Dirty malformed relationship DOM is rejected again at
  save time. Failed content-control image replacement also leaves no partially
  inserted drawing, media part, Content Types entry, or dirty state. Custom XML
  synchronization validates its relationship part and matches the exact
  ``customXmlProps`` relationship type instead of accepting a URI suffix.
  Valid OPC relationship element names are now resolved by expanded QName, so
  default-namespace and prefixed ``Relationships``/``Relationship`` forms work
  across root, document, header/footer, and Custom XML relationship parts.
  Every loaded ``.rels`` part now receives ECMA-376 MCE preprocessing with only
  the OPC Relationships namespace configured as understood. A full-tree,
  iterative syntax pass validates namespace conformance, every MCE directive,
  every wrapper, and nested ignored or unselected content. Branch selection
  evaluates ``Choice/@Requires`` in order until the first supported Choice;
  only the selected branch executes content-semantic ``ProcessContent`` and
  ``MustUnderstand`` handling. Ignored and unselected content remains
  syntax-checked but does not execute those semantics. A foreign element's own
  ``Ignorable``/``ProcessContent`` declarations determine whether it is
  discarded or unwrapped during semantic preprocessing. A foreign wrapper
  selected by ``ProcessContent`` also
  enforces its own ``MustUnderstand`` before the wrapper is removed. Invalid or
  obsolete MCE fails closed in strict and
  tolerant modes. Dirty rewrites preserve XML declarations, comments,
  processing instructions, and valid UTF-8 relationship text/CDATA while
  serializing only the sanitized selected view.
  Sanitized output is bounded to 1,000,000 elements and 262,144 attributes, and
  each element can hoist at most 4,096 effective namespace bindings, preventing
  ``ProcessContent`` namespace-declaration amplification. Namespace resolution,
  copying, comparison, context maintenance, sorting, and binding hoists also
  share a cumulative 64 MiB work budget; exhaustion returns
  ``archive_limit_exceeded`` without changing the source DOM.
  Namespace lookup no longer allocates inside ``noexcept`` resolution, and a
  standard allocation failure during MCE preprocessing is returned as
  ``std::errc::not_enough_memory`` instead of terminating or escaping the public
  document-open path. Every eager MCE preprocessing failure is an explicit fatal
  result in both strict and tolerant modes, so root-relationship OOM cannot be
  downgraded to a diagnostic or overwritten by a generic structure error.
  The reserved ``xml`` namespace remains strict on MCE wrappers and package
  elements, while ``xsi`` now follows the ordinary foreign-namespace rules: it
  is discarded only when explicitly declared ignorable and otherwise causes a
  namespace mismatch.
  Mutations preserve existing prefixes and use the root prefix for new child
  relationships; ``Id``/``Type``/``Target``/``TargetMode`` remain required to
  be unqualified attributes. Settings, numbering, and styles attachment now
  applies the same guard before loading or changing any package state.
- Resolve ``[Content_Types].xml`` ``Types``/``Default``/``Override`` elements
  by expanded QName instead of a fixed lexical spelling. Valid prefixed forms
  can be inspected, mutated, repaired, saved, and reopened while preserving the
  root prefix. Namespace shadowing or resets, unexpected/nested content, any
  text or CDATA (including whitespace), and invalid attributes are diagnosed;
  tolerant loading keeps the original part available for inspection and
  byte-preserving save, but Content Types-dependent mutations fail closed.
- Require every external image input to resolve to a regular file and bound it
  to 256 MiB. Image append, replacement, bookmark, content-control, and
  ``TemplatePart`` paths reject directories, FIFOs, sockets, devices, and
  symlinks to non-regular targets before opening them, while preserving
  symlink-to-regular compatibility. Unsupported extensions fail before size
  queries, allocation, open, or data reads. Non-throwing metadata checks plus
  same-handle type validation prevent an ordinary POSIX FIFO substituted by a
  symlink race from waiting for a writer; this does not promise bounded latency
  for arbitrary device drivers, FUSE implementations, or network filesystems.
  Chunked reading and a limit-plus-one probe prevent file-growth races from
  bypassing the in-memory input limit. Native read errors retain their numeric
  OS error in diagnostics, and preflight/POSIX ``fstat(EOVERFLOW)`` is treated
  as an unrepresentable, over-limit input rather than a generic metadata
  failure.
- Enforce entry-count and central-directory metadata limits inside miniz before
  allocating or reading the complete ZIP directory. Physical names retain
  their raw byte length, so embedded NUL bytes cannot be truncated into a
  different apparently safe entry name.
- Reject DOCX archives with unsafe, duplicate, ASCII-case-equivalent, or
  raw/percent-equivalent physical entry names before extraction. Strict mode
  requires ASCII package names with uppercase percent escapes; tolerant mode
  can read valid legacy raw-Unicode names but still rejects logical collisions.
  Diagnostics and CLI JSON escape malformed/control bytes. Rewrites emit one
  canonical percent-encoded physical entry, so Chinese, Japanese, emoji, and
  other Unicode logical part names remain portable across ZIP implementations.
- Enforce the complete OPC PartName segment contract: RFC 3986 ``pchar``
  syntax, non-empty/non-dot segments, no dot-terminated segments, and no two
  parts where one name is derived by appending segments to the other. Content
  type ``Override`` and ``Default`` declarations are validated and compared by
  their case-insensitive logical identities in both strict and tolerant modes.
  Every ``ContentType`` value must also be present, valid UTF-8, and use valid
  media-type token, parameter, and quoted-string syntax.
- Apply the XML part size and compression-ratio limits according to a part's
  semantic relationship, even when an XML relationship target uses a binary
  extension. Every lazy reopen, Custom XML synchronization, drawing-image
  extraction, and save-source copy revalidates the complete current ZIP before
  extraction. Reopened sources are compared with the ordered metadata snapshot
  captured by ``open()`` (physical/canonical/logical names, CRC32, compressed and
  uncompressed sizes, directory flag, and order); mismatches return
  ``source_archive_changed`` before old DOM state can be combined with another
  package generation. Same-source saves repeat the check immediately before
  replacement, validate finalized output against the original open limits, and
  refresh the snapshot only after replacement succeeds. CRC32 is documented as
  a consistency signal rather than cryptographic authentication, and callers
  still need external locking for strict multi-writer coordination.
- Propagate ZIP reader-end/file-close failures instead of committing a lazy
  result or replacing a save target after the source archive could not be
  closed cleanly.
- Replace input-depth-dependent recursive DOCX/XML traversals with iterative
  preorder or explicit-frame walks, preventing deeply nested package XML from
  exhausting the native call stack.
- Destroy normal and compact pugixml subtrees iteratively so deeply nested XML
  cannot exhaust the native stack during reset, failure cleanup, or document
  destruction.
- Reject malformed table geometry above Word's 63-column limit instead of
  allowing oversized ``gridSpan`` values to reach structural or clone
  mutations.
- Reject non-finite or unrepresentable SVG dimensions and checked-arithmetic
  violations in WebP chunks, TIFF offsets, and floating-image crop conversion.

### Fixed

- Make direct table, row, and cell property updates publish staged
  WordprocessingML subtrees instead of mutating live `w:tblPr`, `w:trPr`, or
  `w:tcPr` nodes incrementally. The completed batch covers table width, layout,
  alignment, indent, spacing, floating position, default margins, style, and
  border clears; row height, cant-split, and repeated-header set/clear pairs;
  and cell width, fill, border, margin, vertical-alignment, and text-direction
  updates. Allocation or checked-XML failure now rolls back the replacement and
  preserves unrelated XML. Clearing the last nested margin, border, or row
  property also preserves the established empty-container deletion semantics.
- Map pugixml ``status_out_of_memory`` consistently to
  ``std::errc::not_enough_memory`` across eager open, tolerant OPC validation,
  lazy singleton loads, related parts, OMML fragments, and Custom XML sync.
  Root relationships and Content Types can no longer turn parser OOM into a
  recoverable tolerant diagnostic, and Custom XML can no longer silently skip
  an item for that reason.
- Replace unchecked pugixml ``reset(source)`` copies in save pruning and package
  repair with an atomic checked clone. Every node, name, value, and attribute
  allocation must succeed before the clone is published; clone or repair
  mutation failure leaves the source DOM and output target unchanged and
  returns ``std::errc::not_enough_memory``. The checked clone preserves the
  order and multiplicity of malformed duplicate attributes so structural
  validation still rejects them instead of accidentally normalizing the input.
- Make Custom XML data-binding synchronization transactional across the body and
  all loaded headers and footers. Clone or rewrite allocation failure now leaves
  the DOM, unsaved edits, dirty state, and existing handles unchanged; a
  successful non-empty synchronization publishes every isolated copy together
  and invalidates the retired XML-backed handles, while a zero-update result
  preserves them.
- Make style rename, merge, restore, and clean multi-operation refactor batches
  publish checked work copies of styles, body, loaded headers/footers, document
  relationships, and Content Types exactly once. A later operation or allocation
  failure can no longer leave an earlier style/reference rewrite committed or be
  reported as success after ``pugixml::set_value`` silently failed. Duplicate
  restore usage hits are rejected before mutation, and successful non-empty
  operations explicitly retire the previous XML-handle generation.
- Make settings, numbering, and styles singleton-part attachment transactional
  across ``word/_rels/document.xml.rels`` and ``[Content_Types].xml``. Both
  metadata DOMs are structurally validated, checked-cloned, and completely
  populated before either live DOM or dirty flag is published. Parser, clone,
  node-name, attribute, or standard allocation failure now returns an explicit
  error without leaving a relationship, Override, or half-attached part behind;
  the same ``Document`` can retry the operation safely. A part first attached
  to an existing source archive is immediately marked dirty, ensuring that a
  later content-mutation failure cannot save dangling metadata without the new
  XML part.
- Make ``import_numbering_catalog(...)`` an all-or-nothing transaction. ID
  planning, every abstract definition and instance, and the returned summary
  are completed against a checked clone before singleton metadata or the live
  numbering DOM is published. Pugixml or standard allocation failure now leaves
  an existing numbering part byte-preservable, leaves a missing part unattached,
  reports zero imported items, and allows a safe retry on the same ``Document``.
- Make direct paragraph and paragraph-style numbering mutations all-or-nothing
  across their target XML, numbering/styles DOMs, document relationships,
  Content Types, part-presence flags, and dirty state. Foreign or stale
  ``Paragraph`` handles are rejected before either document is changed, and
  every validation, identifier-planning, attachment, clone, or allocation
  failure preserves all published state and existing handles. Setting numbering
  canonicalizes duplicate direct ``w:numPr`` children into one schema-ordered
  element; clearing removes every direct duplicate and treats an already-clear
  target as a true no-op. In particular, clearing the implicit ``Normal`` style
  in a package without a styles part no longer creates ``word/styles.xml``, a
  relationship, a Content Types Override, or dirty state. Successful direct
  paragraph numbering operations replace only ``w:pPr`` and preserve existing
  ``Paragraph`` and ``Run`` handles.
- Make direct paragraph and run style mutations reject foreign or stale handles
  before touching either package. Setters now prepare the property subtree and
  styles-part attachment as checked work, publish only after every fallible
  step succeeds, preserve the same live handle for retry after allocation
  failure, and canonicalize duplicate direct ``w:pStyle``/``w:rStyle`` children
  to one schema-first node. Clear operations remove every duplicate style child
  from the direct property container.
- Resolve OPC relationship targets as platform-independent UTF-8 package paths
  instead of host filesystem paths. Nested header/footer parts, their
  relationship parts, and image targets now preserve Chinese, Japanese, emoji,
  spaces, and relative ``..`` segments consistently on Windows and POSIX.
- Preserve legal encoded ``#``/``?`` bytes and colon-bearing package segments,
  while refusing to normalize invalid internal output names during relationship
  emission. Image allocation, section-related parts, and semantic diff now use
  canonical package-part identity instead of raw path spelling.
- Validate POSIX CLI ``argv`` as UTF-8 and reject invalid Windows UTF-16
  surrogate sequences while preserving valid empty, Chinese, Japanese, and
  emoji arguments.
- Preserve numbering lookup failures from ``Document`` and ``TemplatePart``
  paragraph inspection instead of clearing the error and returning metadata
  that appeared complete.
- Fixed ``Document`` move construction and assignment so transferred internal
  handles are rebound, handles previously obtained from either object are
  invalidated, and moved-from documents remain safely reusable.
- Made section reordering a checked clone/build/publish transaction. Allocation
  failure now preserves the original body, settings metadata, dirty state, and
  every existing handle; success invalidates handles into the rebuilt body
  without invalidating unrelated header or footer handles. Reordering no longer
  removes unrelated ``w:titlePg`` or ``w:evenAndOddHeaders`` metadata.
- Made physical header/footer part removal transactional across the main
  document, removed-entry bookkeeping, and part ownership while preserving
  user-owned first-page/even-page settings metadata. Any
  failure preserves the complete published package and existing handles; a
  successful removal advances the document generation before destroying the
  retired part, so no previously returned XML-backed handle can access freed
  storage.
- Made text replacement in an existing resolved header/footer part build and
  validate the complete replacement in isolation before publishing it. Standard
  or pugixml allocation failure leaves the part and all handles unchanged;
  success retires only the replaced part subtree, while body and unrelated
  story handles remain valid.
- Made section append, insert, and removal prepare the complete body in an
  isolated checked DOM. Allocation failure no longer leaves a partial section
  break, and successful structural publication invalidates only body-backed
  handles while preserving loaded header/footer handles. Clearing copied
  references no longer removes the section-local ``w:titlePg`` marker, while
  removing a final section still keeps the surviving previous section's own
  page-mode semantics.
- Made header/footer creation, assignment, reference copy/removal, and part
  reordering transactional. Failed edits preserve document XML, relationships,
  Content Types, settings, dirty state, physical part order, and all existing
  handles. Successful non-structural reference edits and part reorders preserve
  public story handles. Copying or removing references no longer globally
  deletes caller-owned ``w:titlePg`` or ``w:evenAndOddHeaders`` metadata, and
  malformed or duplicate source references are rejected instead of propagated.
  Reference-only removal no longer requires a mutable document relationships
  part, allowing tolerant repair workflows to remove a bad section reference
  while byte-preserving the malformed ``document.xml.rels`` part.
- Made ``set_section_page_setup(...)`` publish only the prepared ``w:sectPr``
  subtree after all checked allocations succeed. Failure leaves the complete
  document unchanged, while success preserves existing body, table, and
  header/footer handles and unrelated section metadata.
- Fixed review-note and tracked-change identifier allocation at signed 64-bit
  exhaustion, including multi-ID operations that must reserve identifiers
  before mutating XML and tracked-change scans across every applicable document
  story.
- Fixed existing-note/comment edits so missing, out-of-range, or structurally
  unusable targets do not create review parts, relationships, Content Types
  entries, or dirty package state before failing.
- Fixed numbering mutations so ``abstractNumId`` and ``numId`` exhaustion is
  reported accurately and both identifiers are reserved before any definition,
  instance, style, or paragraph mutation.
- Fixed table creation, row/cell edits, merge/unmerge, and row/table clone
  operations so rejected or invalid 64-column geometry leaves XML unchanged.
- Fixed Custom XML archive enumeration/read/close error propagation and applied
  semantic XML limits to item, properties, and relationships parts regardless
  of their extension.
- Fixed strict run/style font-size parsing and writing for signs, trailing text,
  zero, NaN/infinity, and unsigned half-point overflow without partial DOM
  mutation.

## [1.13.3] - 2026-07-15

### Security

- Hardened POSIX document saves so transaction files remain mode `0600` while
  document bytes are being written. Existing destination permissions are
  preserved, while new files receive the process `umask` result only before
  synchronization and atomic replacement.
- Fixed undefined signed arithmetic in the vendored ZIP PKWARE keystream
  calculation and released ZIP entry state on failed output paths.

### Added

- Added optional ASan/UBSan instrumentation and Clang libFuzzer targets for
  untrusted DOCX packages and CLI JSON values, with seed corpora and a dedicated
  GitHub Actions workflow.
- Added a frozen `v1.13.2` source-consumer check and exported
  `FeatherDoc_ABI_VERSION=1.13`. Linux and macOS shared libraries now encode the
  `1.13` ABI line in their `SOVERSION`.
- Extended install-consumer coverage to save and reopen documents below paths
  containing Chinese, Japanese, emoji, and spaces.

### Fixed

- Fixed atomic saves so the temporary archive is flushed and synchronized
  before replacement, then the parent directory is synchronized after
  replacement on POSIX systems.
- Added distinct errors for pre-replacement file synchronization failure and
  post-replacement directory synchronization failure. Callers can now tell
  whether the original file was preserved or the new file is already visible
  but crash durability could not be confirmed.
- Fixed output-entry cleanup after ZIP write or close failures so retries do
  not retain entry resources and failed saves leave no transaction files.
- Fixed the release metadata documentation checker so the repository's current
  bilingual Sphinx index is validated independently from excluded internal
  governance documents, with both contracts reported in its JSON summary.

## [1.13.2] - 2026-07-14

### Fixed

- Fixed the standard Word visual smoke document so its result cell no longer
  renders the existing `Completed` text twice before the explanatory line.
- Fixed screenshot evidence validation so sparse Word pages are checked across
  every pixel instead of a fixed sample grid, while genuinely blank pages are
  still rejected.
- Fixed the release install smoke wrapper so the expected rejection of an
  unavailable `Pdf` component is reported as diagnostic output instead of a
  fatal PowerShell native-command error. Core consumption and Unicode DOCX
  output remain required before the smoke test passes.
- Fixed the Word visual release gate on Windows hosts where Python is available
  only through `py.exe`. All Word visual scripts now share one validated Python
  resolver with `python`, `python3`, `py`, and
  `FEATHERDOC_PYTHON_EXECUTABLE` support instead of carrying 49 divergent
  command-name checks.
- Fixed material-safety CTest shards so their explicit timeout matches the
  release-candidate timeout budget. A successful shard that takes slightly
  longer than 60 seconds is no longer reported as a false release failure.
- Fixed the content-control data-binding governance regressions to use their
  measured Windows timeout budget. Successful end-to-end CLI scenarios are no
  longer discarded at the previous 60-second boundary.
- Fixed the table-style quality visual regression to use a dedicated
  three-minute Windows budget. Its completed DOCX repair and review evidence is
  no longer discarded at the generic two-minute candidate boundary.
- Fixed the Word visual release gate so persisted screenshot-backed task
  verdicts are consolidated before the gate completes. A fully reviewed gate
  now reports `pass` instead of retaining the initialization-only
  `pending_manual_review` value.

## [1.13.1] - 2026-07-13

### Added

- Added a relocatable installed `Pdf` CMake component when FreeType, ZLIB,
  PNG, and enabled HarfBuzz support come from discoverable packages, including
  an external-consumer smoke test that writes to a Unicode Windows path.

### Changed

- Isolated optional PDF targets, headers, CLI sources, and dependencies from
  the default Word/Core package. Core-only consumers do not discover PDF
  dependencies even when the installed package also contains `Pdf`.
- Removed machine-specific vcpkg paths and cross-triplet dependency scanning
  from PDF configuration. Build-tree fallback dependencies no longer make the
  PDF writer appear as an installable component.

### Fixed

- Fixed the GitHub release transaction so CI-artifact manifests are audited
  under their explicit skipped-visual boundary before a draft is published.
  A failed manifest audit now leaves the release in draft state.

## [1.13.0] - 2026-07-12

### Breaking Changes

- Removed the public raw-XML constructors and node rebinding setters from
  `Run`, `Paragraph`, `Table`, `TableRow`, and `TableCell`. Callers must now
  obtain these handles from `Document`, `TemplatePart`, or their parent handle.
  Although this release remains in the 1.x series, this is an intentional
  source-compatibility break that permanently removes the unsafe legacy API.
- Changed no-argument `Document::open()` to perform strict OPC package
  validation by default. Historical damaged packages must explicitly opt into
  tolerant validation through `document_open_options`.

### Security

- Added bounded DOCX archive processing with limits for entry count, per-entry
  XML and binary sizes, total uncompressed size, and compression ratio.
- Added bounded UTF-8 CLI input handling with a 16 MiB file limit and a maximum
  JSON nesting depth of 128.
- Replaced permissive integer parsing and overflowing identifier allocation
  with strict range-checked parsing and structured exhaustion errors.

### Changed

- Replaced non-owning raw XML handles with generation- and node-epoch-tracked
  handles. Package reloads invalidate all previous handles, while subtree
  removal invalidates only handles that refer to removed nodes.
- Split the table, table-row, table-cell, and table-property implementations
  from stitched `.inc` sources into independent translation units.
- Added a shared CLI core library so the executable and CLI tests reuse parsing,
  validation, and output implementations instead of compiling duplicate copies.
- Moved XML handle lifetime bookkeeping behind an implementation boundary to
  reduce MSVC COFF section pressure and make parallel links deterministic.

### Added

- Added strict and tolerant package validation modes, configurable archive
  limits, structured DOCX package errors, and package-repair CLI support.
- Added lifecycle, malformed-package, archive-limit, numeric-boundary, atomic
  save, Unicode-path, CLI UTF-8, and install-consumer regression coverage.
- Added planned project-template business corpus registration actions to the
  project-template smoke manifest check JSON/text reports so contract and
  tender template blockers remain machine-readable without reparsing the
  manifest.
- Added planned project-template registration action smoke-contract details to
  the manifest description text report and docs so command-line reviewers can
  see required follow-up smoke coverage without reopening raw manifests.
- Added a generated lightweight contract project-template smoke fixture with
  schema-baseline and render-data coverage so the legal contract business
  corpus moves from planned tracking to a registered smoke entry.
- Added a generated lightweight tender project-template smoke fixture with
  schema-baseline, render-data, and visual-smoke coverage so the procurement
  tender corpus completes the registered business-template set.
- Added fixed/autofit/unspecified table layout-mode evidence to table
  inspection, semantic diffing, table layout delivery reports, rollups,
  governance summaries, and release handoff metric details so Word table width
  reviews can find fixed-layout grids without reopening raw DOCX XML.
- Added release material safety coverage for fixed/autofit/unspecified table
  layout-mode counts so packaged release manifests and entry materials cannot
  silently drop Word table width evidence during release-note or bundle
  generation.

### Fixed

- Fixed DOCX saves so they use unique same-directory temporary files, verify ZIP
  finalization and truncation, and atomically replace the destination without
  deleting user-owned `.tmp` or `.bak` files.
- Fixed Windows paths containing Chinese, Japanese, emoji, spaces, or long path
  components by consistently converting filesystem paths to UTF-8 before calls
  into miniz and CLI serialization.
- Fixed stale document handles after reopen, repair, subtree deletion, and
  document destruction so they fail safely instead of retaining dangling
  `pugi::xml_node` references.
- Fixed DOCX functional smoke readiness so default runs can fall back to the
  current release asset visual gallery and release evidence ZIPs when legacy
  Word visual smoke directories are missing or stale, while still preserving
  explicit `-VisualSmokeRoots` behavior.

## [1.12.4] - 2026-06-21

### Added

- Added missing business document type entry details to the schema patch
  confidence calibration report Markdown and summary JSON so reviewers can
  inspect incomplete business-dimension metadata without reopening raw
  artifacts.
- Added missing source entry details to the schema patch confidence
  calibration report Markdown and summary JSON so reviewers can inspect
  incomplete source metadata without reopening raw artifacts.

## [1.12.3] - 2026-06-19

### Added

- Added project-template workflow dashboard evidence to release candidate
  summaries and release-facing materials so reviewers can see readiness status,
  blocker and warning counts, grouped next actions, and source report paths
  without reopening intermediate JSON files.
- Added project-template business corpus metadata to schema confidence and
  smoke-manifest flows, including registered/planned corpus profiles for
  invoice, contract, policy, report, notice, and tender template categories.
- Added a dedicated `project-report-schema-baseline-smoke` corpus entry to the
  project-template smoke manifest so report coverage is tracked separately from
  the policy baseline entry while reusing the resolved schema fixture.
- Added schema approval reviewer-action metadata across approval history,
  delivery readiness, release blocker rollups, governance handoff, release
  notes, reviewer checklists, and release asset manifests.
- Added content-control repair action classification for release-blocking,
  auto-repair candidate, and manual-confirmation-required actions, with the
  same action identifiers preserved in release materials.
- Added stricter release asset manifest and GitHub Release upload evidence
  checks for ZIP asset selection, remote asset URLs, release URLs, upload host
  consistency, release path prefixes, and integer metrics.
- Added bilingual Word workflow entrypoint documentation and a long-running
  task board/backlog for continuing release governance work on the `dev`
  branch.

### Changed

- Hardened release refresh and publish workflows so generated release artifacts
  are written under a fixed output root and stale workspace-local output is
  cleaned safely before upload.
- Tightened project-template smoke runner and template schema CLI build
  helpers so configure/build output stays quiet and build-mode CLI discovery
  resolves to an absolute binary path.
- Strengthened release material safety tests so `START_HERE.md`,
  `ARTIFACT_GUIDE.md`, `REVIEWER_CHECKLIST.md`, `release_handoff.md`, release
  body, and release summary keep the same machine-readable governance fields.

### Fixed

- Fixed release entry material safety regressions where ready or blocked
  project-template dashboard action groups could lose `blocker`, `entries`,
  source, or action markers in reviewer-facing materials.
- Fixed project-template smoke manifest validation so single-entry manifest
  properties stay enumerable and the report corpus anchor resolves to the
  dedicated `project-report-schema-baseline-smoke` entry.
- Fixed release asset manifest validation so `upload.remote_assets` cannot
  include the manifest itself, unrelated assets, malformed remote URLs,
  mismatched release tags, query or fragment polluted URLs, or non-integer size
  and download-count metrics.
- Fixed a selector-based CLI test output collision by giving the bookmark
  template-table patch case a unique JSON filename, so parallel runs no longer
  race on the same artifact.

## [1.12.2] - 2026-06-16

### Added

- Added `featherdoc_cli export-pdf --expand-header-footer-page-placeholders`
  so header and footer `{{page}}` / `{{total_pages}}` placeholders can be
  expanded during PDF export, with the effective export switches reported in
  both `--json` and `--summary-json` output.
- Added the bilingual `docs/en/api/pdf_workflow.rst` and
  `docs/zh-CN/api/pdf_workflow.rst` pages plus README links for the
  experimental PDF export CLI entry point, supported options, JSON summary
  shape, and current scope limits.
- Documented the `export-pdf --json` failure result contract, including parse,
  open, export, and summary failure stages.
- Added a stable schema marker to the raw PDF visual release-gate preflight
  summary so downstream governance and readiness evidence can identify it
  without relying on path conventions.
- Added PDF floating table regression coverage for preservation-only wrapping
  metadata so `leftFromText`, `rightFromText`, non-paragraph `topFromText`, and
  `tblOverlap` stay layout-neutral until full Word-compatible table wrapping is
  implemented.
- Added PDF floating table support-boundary evidence to the table layout
  delivery report, rollup, and governance summaries so release reviewers can
  distinguish the stable PDF geometry subset from metadata-only wrapping scope.
- Added table layout governance Markdown details for metadata-only PDF floating
  table fields and reviewer-required wrapping boundaries.
- Added machine-readable PDF floating table field lists to table layout rollup,
  governance, handoff, and release bundle materials so reviewers can see the
  concrete metadata-only and review-required boundaries without reopening the
  source layout JSON.
- Added a table layout governance `-FailOnIssue` regression and CTest
  registration so issue-triggered release-gate failures stay covered.
- Added release metadata docs checker coverage for the documentation
  maintenance overview so the release metadata pipeline and checklist remain
  linked from the maintenance entrypoint.
- Added release metadata docs checker summary-label assertions and checklist
  entrypoint regression coverage for the documentation maintenance overview.
- Documented and guarded strict release metadata gate switches for blocker,
  missing-report, and warning failures in release rollup and handoff flows.
- Added release governance handoff `-FailOnBlocker` regression coverage and
  CTest registration so blocker-triggered handoff exits stay guarded.
- Added content-control data-binding governance report CTest registration for
  aggregate, `-FailOnBlocker`, and `-FailOnWarning` scenarios.
- Added style-merge restore audit CTest registration for clean and issue
  scenarios, with the style confidence route contract guarding the entries.
- Added style-merge suggestion review and reviewed-apply CTest registration
  for success and review-gate failure scenarios.
- Added DOCX functional smoke readiness `-FailOnWarning` regression coverage
  and CTest registration for pending visual-review warnings.
- Added project-template smoke candidate discovery `-FailOnUnregistered`
  regression coverage and CTest registration.
- Added project-template smoke manifest description regression coverage and
  bounded CTest registration for adjacent onboarding tests.
- Added project-template smoke manifest checker regression coverage for
  manifest structure, duplicate entries, disabled checks, invalid slots, and
  `-CheckPaths` failures.
- Added project-template smoke manifest entry registration regression coverage
  for JSON snippet merging, duplicate rejection, `-ReplaceExisting`, and path
  normalization.
- Added project-template smoke visual verdict sync regression coverage for
  refreshed review results, undetermined visual-review state, summary markdown,
  and release-candidate summary propagation.
- Added project-template smoke visual verdict failure regression coverage so
  explicit `review_verdict=fail` updates smoke summaries, release summaries,
  and the script exit code as a blocking failure.
- Added lightweight parser coverage for release metadata, script index, Word
  visual preflight, and DOCX functional smoke readiness guard scripts.
- Added script task index regression coverage for reporting unindexed
  repository scripts without treating them as missing indexed scripts.
- Added stable public evidence-path display handling for packaged release
  manifests so project-template and manifest-signoff evidence keeps source
  identity even when packaging runs from an out-of-repository working directory.
- Documented and guarded the release metadata docs checker
  `checked_documents[]`, `checked_document_count`, `checked_document_labels`,
  `checked_document_relative_paths`, and `required_marker_count` summary
  contracts so automation can verify document coverage without inferring it
  from marker counts.
- Added release metadata docs checker guards for the manifest signoff and
  project-template readiness checklist trace markers.
- Added duplicate-reference line diagnostics to the script task index checker
  so repeated `scripts/*.ps1` or `scripts/*.py` entries point reviewers to the
  exact source lines and groups.
- Added script task index regression coverage for duplicate script references
  that span multiple documentation groups.
- Added a stable `featherdoc.project_template_smoke_onboarding_plan.v1` schema
  marker to project-template smoke onboarding plans.
- Added a stable `featherdoc.project_template_onboarding_summary.v1` schema
  marker to project-template onboarding summaries and taught governance readers
  to prefer explicit onboarding evidence schemas.
- Added release-asset packaging regression coverage for warning-only
  project-template delivery readiness contracts.
- Added release-note bundle and docs-contract regression coverage for
  warning-only project-template delivery readiness `needs_review` handoff
  semantics.
- Added packaged release manifest signoff prompts for project-template
  readiness `release_blocker_count` and `warning_count` so warning-only handoff
  evidence remains reviewer-visible before publish.
- Documented the same manifest signoff count fields in the project-template
  readiness checklist and release metadata pipeline route docs.
- Added packaged manifest signoff regression coverage for the 7 required
  project-template governance fields.

### Fixed

- Fixed `export-pdf --json` and `--summary-json` success output so the outer
  JSON result object is closed after the nested `options` object.
- Fixed PDF table layout so floating table horizontal specs and reliable
  page/margin vertical specs affect rendered table placement instead of being
  preserved only in DOCX metadata.
- Fixed PDF table layout so paragraph-anchored floating tables honor
  `topFromText` as spacing above the table.
- Fixed Debug PDF CTest runtime-path resolution so `pdf_cli_export` uses Debug
  vcpkg DLL directories instead of release-only runtime paths.
- Clarified historical PDF visual validation changelog wording so old
  reusable-build and baseline-output blocker notes do not read as current
  release status.
- Fixed project-template delivery readiness so warning-only evidence gaps report
  `needs_review` instead of `ready`, and direct onboarding summary/plan evidence
  keeps its stable source schema in propagated blockers and action items.
- Fixed release-note bundle warning-only readiness regression fixture selection
  so the coverage runs consistently under PowerShell 7 CI.
- Fixed release short summaries so project-template readiness governance lines
  preserve `release_blocker_count` and `warning_count`.

## [1.12.1] - 2026-06-03

### Added

- Added the bundled `stb_image` raster probe for PNG, JPEG, GIF, and BMP
  dimension detection, with install/include handling and license notice
  coverage.
- Added raster image regression coverage for PNG, JPEG, GIF, BMP, corrupted
  image bytes, and the package metadata boundary when raster bytes and file
  extensions do not match.

### Changed

- Clarified the CI-artifact release boundary so GitHub release publishing can
  proceed from explicit CI evidence while preserving the skipped Word visual
  gate status in release-facing notes.
- Updated the bilingual Images API reference to document that PNG/JPEG/GIF/BMP
  dimensions are parsed by `stb_image`, while SVG/WebP/TIFF keep FeatherDoc
  format-specific dimension readers.

### Fixed

- Removed FeatherDoc's hand-written PNG/JPEG/GIF/BMP signature gate from the
  image append/replace path so supported raster dimensions are resolved by
  `stb_image` instead of duplicate parser logic.

## [1.12.0] - 2026-05-28

### Added

- Added release metadata docs checks that keep the document-governance
  acceptance page wired to template readiness, content-control repair,
  numbering real-corpus alignment, and table-layout delivery quality evidence.
- Added content-control governance repair-plan `open_command` passthrough so
  reviewer-facing repair feasibility rows can link back to the report rebuild
  command when they originate from action items.
- Added a stale `codex/*` branch inventory that records which remote branches
  are not fully merged and why they should not be deleted without an explicit
  archive or discard decision.
- Added a stale `codex/*` branch inventory documentation contract so the
  reference-branch retention, preflight readiness, and deletion safeguards stay
  wired into lightweight regression checks.
- Added conservative PDF repeated-header abbreviation and same-token word-order
  matching for common cross-page table headers such as `Qty`/`Quantity`,
  `Amt`/`Amount`, `Project Status`/`Status Project`, and parenthesized unit
  labels such as `Amount USD`/`Amount (USD)`, while keeping semantic header
  changes split into separate editable tables.
- Added a PDF visual validation status documentation contract that keeps the
  memory preflight guard, current blocker counts, and "do not run the full
  visual gate yet" boundary visible in release-facing docs.
- Added PDF repeated-header continuation diagnostics that expose whether a
  matched source header used exact, normalized text, plural variant, canonical
  abbreviation, or token-set word-order matching.
- Added `featherdoc_cli set-table-width`, `clear-table-width`,
  `set-table-layout-mode`, and `clear-table-layout-mode` so body-table total
  width and layout mode can be edited without dropping to the C++ API, including
  `edit_document_from_plan.ps1` operation support for table width and layout
  mode edits.
- Added `featherdoc_cli set-table-alignment`, `clear-table-alignment`,
  `set-table-indent`, `clear-table-indent`, `set-table-cell-spacing`, and
  `clear-table-cell-spacing` plus edit-plan operations for body-table placement
  and spacing metadata.
- Added `featherdoc_cli set-table-default-cell-margin`,
  `clear-table-default-cell-margin`, `set-table-border`, and
  `clear-table-border` plus edit-plan operations for table-level default cell
  margins and `w:tblBorders` edges.
- Added `featherdoc_cli set-table-style-id` and `clear-table-style-id` plus
  edit-plan operations for assigning and removing body-table `w:tblStyle`
  references.
- Added `featherdoc_cli set-table-style-look` and `clear-table-style-look` plus
  edit-plan operations for assigning and removing body-table `w:tblLook`
  style-routing flags.
- Added `featherdoc_cli remove-table` and `remove_table` / `delete_table`
  edit-plan operations for deleting a selected body table.
- Added `featherdoc_cli insert-table-before` and `insert-table-after` plus
  edit-plan operations for creating empty sibling body tables around an
  existing table.
- Added `featherdoc_cli insert-table-like-before` and
  `insert-table-like-after` plus edit-plan operations for cloning a selected
  body table's structure and formatting while clearing copied cell text.
- Added `featherdoc_cli insert-paragraph-after-table` plus an edit-plan
  operation for inserting follow-up body paragraphs immediately after a
  selected table.
- Added `set_table_position` and `clear_table_position` edit-plan operations
  that reuse the existing floating table `w:tblpPr` CLI placement controls.
- Added edit-plan operations for body-table row edits: `append_table_row`,
  `insert_table_row_before`, `insert_table_row_after`, `remove_table_row`, and
  `delete_table_row`.
- Added edit-plan operations for template-part table row edits:
  `append_template_table_row`, `insert_template_table_row_before`,
  `insert_template_table_row_after`, `remove_template_table_row`, and
  `delete_template_table_row`.
- Added edit-plan operations for template-part table column edits:
  `insert_template_table_column_before`, `insert_template_table_column_after`,
  `remove_template_table_column`, and `delete_template_table_column`.
- Added `set_template_table_cell_text` and
  `set_template_table_cell_block_texts` edit-plan operations for template-part
  table cell text updates.
- Added `set_template_table_row_texts` and `set_template_table_rows_texts`
  edit-plan operations for contiguous template-part table row text updates.
- Added `merge_template_table_cells` / `merge_template_table_cell` and
  `unmerge_template_table_cells` / `unmerge_template_table_cell` edit-plan
  operations for template-part table cell merge and split workflows.
- Added `set_template_table_from_json` / `patch_template_table_from_json` and
  `set_template_tables_from_json` / `patch_template_tables_from_json`
  edit-plan operations for single-table and batch template-table JSON patches.
- Added content-control edit-plan operations for text, paragraph, table,
  table-row, image, form-state, and Custom XML sync workflows by tag or alias.
- Added bookmark rich-replacement edit-plan operations for full-table
  replacement, block removal, inline image replacement, floating image
  replacement, and single or batched block-visibility updates.
- Added edit-plan operations for body-table column edits:
  `insert_table_column_before`, `insert_table_column_after`,
  `remove_table_column`, and `delete_table_column`.
- Added `set_table_row_cant_split`, `clear_table_row_cant_split`,
  `set_table_row_repeat_header`, and `clear_table_row_repeat_header`
  edit-plan operations, with clear-row-height coverage for row layout metadata.
- Added `set_table_cell_margin`, `clear_table_cell_margin`,
  `set_table_cell_text_direction`, and `clear_table_cell_text_direction`
  edit-plan operations for per-cell spacing and text-flow metadata.
- Added `set_table_cell_width` and `clear_table_cell_width` edit-plan
  operations, plus regression coverage for clearing direct table-column widths.
- Expanded edit-plan regression coverage for clearing direct table-cell fill,
  border, vertical alignment, and horizontal alignment overrides.
- Added a free-memory guard to `scripts/run_reused_build_check.ps1` so reused
  local build/test passes refuse to start on memory-starved workstations unless
  the operator explicitly skips the guard.
- Added the same low-memory preflight guard to the PDF visual release gate so
  visual validation refuses to start when the workstation is already
  memory-starved.
- Added PDF visual preflight governance reporting for free-memory guard
  outcomes so release-blocker summaries explain whether resource pressure, not
  missing PDF artifacts alone, is blocking visual validation.
- Added memory-guard parameter passthrough to the PDF visual preflight
  governance report entry point so auto-generated preflight summaries use the
  same workstation resource threshold as the visual gate.
- Added PDF visual preflight memory-guard details to release blocker runbooks
  so reviewer checklists show whether low memory is an active blocker before
  preparing build outputs or running the full gate.
- Documented the PDF visual release-blocker runbook memory fields so the
  status page matches the reviewer checklist output.
- Recorded the latest lightweight PDF preflight and governance-report result
  so the status page distinguishes the current build/baseline blockers from
  the passing memory guard.
- Tightened PDF visual preflight build-dir auto-detection so generic `build`
  directories are not treated as reusable CMake builds unless they contain
  `CMakeCache.txt` or `CTestTestfile.cmake`.
- Added a plain-build regression case for PDF visual preflight so a repository
  with only `build/tmp` still reports the requested `.bpdf-roundtrip-msvc`
  directory as missing instead of silently selecting an unrelated build folder.
- Added top-level `output_gap_count` and `missing_output_count` fields to the
  PDF visual preflight summary so release governance and status docs can use
  the same missing-output totals without recomputing them.
- Added the same PDF preflight output-gap totals to release blocker runbooks
  and release metadata pipeline docs so reviewers see the grouped and total
  missing-output counts before preparing build outputs.
- Recorded the updated PDF visual preflight blocker count after stricter
  reusable-build auto-detection stopped selecting plain `build` directories.
- Documented the stricter PDF preflight reusable-build selection in the stale
  branch inventory so old `auto:build` evidence does not drive branch cleanup
  decisions.
- Documented the then-current PDF visual validation boundary, including the
  free-memory preflight check, governance passthrough, and the reusable-build
  and baseline-output blockers that were active before later full-gate closure.

### Fixed

- Fixed Windows runtime DLL copying for CLI-oriented test executables so
  vcpkg FreeType/Harfbuzz companions such as zlib, bzip2, and Brotli DLLs are
  available without an ad hoc `PATH`.

## [1.11.0] - 2026-05-12

### Added

- Added `PdfDocumentImportOptions::min_table_continuation_confidence` so
  callers can keep low-confidence cross-page PDF table continuations as
  separate editable Word tables while retaining diagnostics for the actual
  confidence and blocker.
- Added `scripts/run_reused_build_check.ps1` as a guarded local validation
  entry point that reuses an existing build directory, refuses concurrent
  FeatherDoc build/test processes, and enforces timeouts to avoid stale local
  build workers.

## [1.10.0] - 2026-05-11

### Added

- Added experimental PDF export/import plumbing behind the opt-in PDF build,
  including PDFio/PDFium integration, document-to-PDF layout adaptation,
  parser probes, and focused import failure classification.
- Added PDF text import into editable `Document` content with preserved page
  text structure, geometry-aware reading order recovery, and regression
  coverage for out-of-order PDF content streams.
- Added conservative PDF table candidate detection and opt-in table import,
  including body-order preservation for mixed paragraph/table content,
  table-first imports without leading empty paragraphs, and negative coverage
  for two-column prose, aligned lists, and invoice-like forms.
- Added PDF table import support for detected column/row spans, merged header
  cells, and repeated source headers, with editable Word table output verified
  by focused parser/import tests and visual evidence.
- Added cross-page PDF table continuation handling with diagnostics, repeated
  header skipping, compatible table merging, and conservative blockers for
  width mismatches, low page starts, intervening paragraphs, and semantic
  header changes.
- Added `build_document_skeleton_governance_report.ps1` with PowerShell
  coverage to export an exemplar numbering catalog, collect style usage, run
  style-numbering audit, and write unified JSON/Markdown governance reports.
- Added `build_document_skeleton_governance_rollup_report.ps1` with PowerShell
  coverage to aggregate multiple document skeleton governance summaries into a
  multi-template numbering catalog exemplar, style-numbering issue, release
  blocker, and action item handoff.
- Added `build_numbering_catalog_governance_report.ps1` with PowerShell
  coverage to combine document skeleton governance rollups with numbering
  catalog manifest checks into one exemplar catalog, style-numbering, drift,
  dirty-baseline, release blocker, and action item gate.
- Added schema approval state, release blockers, action items, and manual
  review recommendations to project-template onboarding summaries and
  onboarding-plan candidates.
- Added `build_project_template_onboarding_governance_report.ps1` with
  PowerShell coverage to aggregate onboarding summaries, onboarding plans, and
  project-template smoke schema approval evidence into one JSON/Markdown
  release-readiness report.
- Added `build_project_template_delivery_readiness_report.ps1` with PowerShell
  coverage to join onboarding governance evidence with schema approval history
  into a final project-template delivery readiness gate.
- Added `build_release_blocker_rollup_report.ps1` with PowerShell coverage to
  normalize release blockers and action items from multiple governance reports
  into one JSON/Markdown release handoff.
- Added optional release blocker rollup inputs to `run_release_candidate_checks.ps1`
  so existing numbering catalog, table layout, and project-template governance
  summaries can be folded into the release-candidate summary and final review.
- Added `write_schema_patch_confidence_calibration_report.ps1` with PowerShell
  coverage to aggregate schema patch review size, approval outcomes, optional
  confidence metadata, bucket summaries, and conservative threshold
  recommendations from existing smoke/history evidence.
- Added table layout delivery report scripts and PowerShell coverage to collect
  table style quality, tblLook repair planning, floating table preset planning,
  dry-run replay, and visual-regression handoff entries.
- Added `build_table_layout_delivery_rollup_report.ps1` with PowerShell
  coverage to aggregate multiple table layout delivery summaries into a
  multi-template table style quality, safe tblLook repair, floating table plan,
  release blocker, and action item handoff.
- Added `build_table_layout_delivery_governance_report.ps1` with PowerShell
  coverage to turn table layout delivery rollups into a final table style,
  safe tblLook repair, floating table review, visual-regression, blocker, and
  action item gate.
- Added release rollup-compatible `action_items` and `next_steps` mirrors to
  table layout delivery governance summaries so final release blocker handoff
  reports retain table style and floating table follow-up actions.
- Added cross-platform CTest registration for the release-candidate blocker
  rollup smoke when `pwsh` is available outside Windows.
- Added release-candidate blocker rollup auto-discovery for the default
  numbering catalog, table layout, content-control data-binding, and
  project-template delivery governance
  reports.
- Added a release governance handoff report that summarizes the default
  numbering catalog, table layout, content-control data-binding, and
  project-template delivery readiness
  reports before final release blocker rollup.
- Added optional nested release blocker rollup output to the release governance
  handoff report for one-command reviewer handoff plus final blocker summary.
- Added release-candidate governance handoff integration so
  `run_release_candidate_checks.ps1` can archive the handoff, optional nested
  blocker/action rollup, and mirrored counts in the release summary/final
  review.
- Added `build_release_governance_pipeline_report.ps1` with PowerShell
  coverage to compose the four final governance reports, release handoff, and
  final blocker/action rollup from existing summary artifacts.
- Added `build_content_control_data_binding_governance_report.ps1` with
  PowerShell coverage to aggregate content-control inspection and Custom XML
  sync evidence into release blockers, action items, and a pipeline-ready
  JSON/Markdown data-binding governance report.
- Added content-control data-binding governance to the release governance
  pipeline so Custom XML sync issues, bound placeholders, lock review, and
  duplicate binding review can reach the final release handoff.
- Added content-control data-binding governance to the default release
  governance handoff and release-candidate auto-discovery so the reviewer-facing
  summary now includes the fourth governance line automatically.
- Added cross-platform CTest registration for the release governance handoff
  smoke when `pwsh` is available outside Windows.
- Added a standalone CLI JSON helper module with focused CTest coverage so
  common CLI output escaping can be validated without running the full CLI
  regression suite.
- Added a standalone CLI parse helper module with focused CTest coverage for
  shared flag, integer, and boolean option parsing.
- Added a standalone CLI usage module with focused CTest coverage for the
  command help text emitted by parse errors and empty CLI invocations.
- Split the CLI styles regression suite into its own `cli_styles` CTest target
  so style-focused CLI coverage can run independently from the full CLI suite.
- Added CTest labels for split CLI/core smoke and heavy suites, and made the
  Linux/macOS workflows run the dedicated `cli_smoke` label after the full test
  pass.
- Added Linux/macOS workflow steps for the dedicated `release_smoke` label so
  release governance handoff and blocker rollup smoke coverage runs in the
  minimal cross-platform CI.
- Added Linux/macOS release governance smoke artifact uploads for blocker
  rollup, governance handoff, and governance pipeline evidence.
- Added a minimal Linux CMake CI workflow with GCC/Clang matrix coverage for
  the core and CLI test build.
- Added a minimal macOS CMake CI workflow and README badges so the project has
  visible Windows, Linux, and macOS build/test coverage.
- Added `run_word_visual_smoke.ps1 -ShowRevisions` and review mutation visual runner passthrough so Word PDF/PNG evidence can render tracked insertion and deletion markup when validating unresolved revisions.
- Added typed insertion/deletion revision authoring APIs and matching CLI commands so review workflows can generate Word revision markup before accepting or rejecting it.
- Added in-place run revision authoring APIs and CLI commands for inserting, deleting, and replacing body runs with Word revision markup.
- Added paragraph text range revision authoring APIs and CLI commands for inserting, deleting, and replacing body paragraph text across run boundaries.
- Added cross-paragraph text range revision authoring APIs and CLI commands for inserting at a body text position and deleting or replacing half-open ranges across body paragraphs.
- Added paragraph text range revision evidence to the review mutation visual regression sample and runner.
- Added cross-paragraph range revision evidence to the review mutation visual regression sample and runner.
- Added in-place paragraph and cross-paragraph text range comment authoring APIs and CLI commands.
- Added comment range retargeting APIs and CLI commands so existing comments can move to paragraph or cross-paragraph text ranges.
- Added comment resolved-state authoring through `commentsExtended.xml`, with API, CLI, inspection, and visual-regression coverage.
- Added comment reply threading through `commentsExtended.xml`, including API, CLI, inspection metadata, recursive reply cleanup, and visual-regression evidence.
- Added comment creation date authoring for comments, text-range comments, and threaded replies through API and CLI.
- Added comment metadata update authoring so existing comments and replies can set or clear author, initials, and date fields.
- Added revision metadata update authoring so existing revisions can set or clear author and date fields.
- Added text range preview diagnostics so API and CLI callers can verify selected body text ranges before writing comments or revisions.
- Added `find_text_ranges(...)` and `find-text-ranges` so automation can locate exact body text matches and reuse returned paragraph offsets for review mutation plans.
- Added `build-review-mutation-plan` so callers can resolve `find_text` requests into guarded review mutation plan JSON before previewing or applying batch revisions.
- Added `before_text` / `after_text` context filters to `build-review-mutation-plan` requests so repeated body text can be resolved by surrounding text instead of brittle occurrence-only selection.
- Added `require_unique` to `build-review-mutation-plan` requests so ambiguous filtered matches fail before a guarded review mutation plan is written.
- Added insertion revision operations to review mutation JSON plans, including `build-review-mutation-plan` insertion before or after matched body text.
- Added paragraph and cross-paragraph comment operations to review mutation JSON plans so `build-review-mutation-plan` can batch author guarded review comments from found body text.
- Added nested/overlapping comment-anchor coverage so `inspect-review` preserves full anchor text for outer comments while review mutation plans still reject overlapping text-changing operations.
- Added `set_comment_resolved` review mutation plan operations with comment index, anchor text, and resolved-state preflight guards.
- Added `append_comment_reply` review mutation plan operations with parent comment index, anchor text, and resolved-state preflight guards.
- Added `set_comment_metadata` review mutation plan operations with comment body, parent index, anchor text, and resolved-state preflight guards.
- Added `replace_comment` and `remove_comment` review mutation plan operations with comment body, parent index, anchor text, and resolved-state preflight guards.
- Added API-level `expected_text` safeguards for paragraph and cross-paragraph text range revision delete/replace authoring.
- Added `--expected-text` safeguards to paragraph and cross-paragraph text range revision CLI delete/replace commands so automation can fail before mutating when selected text has drifted.
- Extended `expected_text` mismatch diagnostics with selected range offsets and segment previews for API and CLI revision authoring.
- Expanded CLI regression coverage for paragraph `--expected-text` mismatch and parse failures.
- Added `preview-review-mutation-plan` so automation can preflight JSON batches of paragraph and cross-paragraph revision delete/replace operations before mutating DOCX files.
- Added `apply-review-mutation-plan` for guarded JSON batch revision authoring with full-plan preflight, overlap rejection, and descending-position application to reduce offset drift.
- Added in-place comment range evidence to the review mutation visual regression sample and runner.
- Added `review_note_summary::anchor_text` for comments and surfaced it in `inspect-review` text/JSON output so review automation can audit the selected text behind each comment.
- Added structured failure fields such as `failure_kind`, `failure_relative_path`, and `failure_expected_text` to release metadata docs check JSON summaries.
- Added `check_release_metadata_docs.ps1 -Quiet` so automation can rely on JSON summaries without success-banner output.
- Added `summary_json_relative_path` to release metadata docs check JSON summaries for portable automation logs.
- Added PowerShell edition and version fields to release metadata docs check JSON summaries for environment diagnostics.
- Added `checker_name` and `checked_at_utc` audit fields to release metadata docs check JSON summaries.
- Added `summary_schema_version` and document/marker count fields to release metadata docs check JSON summaries.
- Added `summary_json_path` to release metadata docs check JSON summaries so automation can record the resolved output path.
- Extended `check_release_metadata_docs.ps1 -SummaryJson` to write failed summaries with `error_message` while preserving non-zero exits.
- Added `check_release_metadata_docs.ps1 -SummaryJson` so release metadata documentation checks can emit machine-readable pass summaries.
- Added a lightweight release metadata documentation checker for pipeline, maintenance checklist, and release policy cross-reference coverage.
- Added a Chinese release metadata maintenance checklist covering field contracts, targeted tests, visual review, and commit hygiene.
- Added Chinese release metadata pipeline documentation covering visual gate, preflight, verdict sync, and release-note bundle metadata contracts.
- Added `write_release_note_bundle.ps1 -SkipMaterialSafetyAudit` for focused regression tests that verify generated bundle content without rerunning the full release material audit.
- Added release artifact guide and start-here rendering for visual gate review task counts so every internal metadata entry point shows total, standard, and curated review scope.
- Added release metadata handoff and reviewer checklist rendering for visual gate review task counts so internal sign-off bundles show total, standard, and curated review scope.
- Added release preflight propagation for visual gate review task counts so `run_release_candidate_checks.ps1` records total, standard, and curated scope in release summaries and final reviews.
- Added release summary synchronization for visual gate review task counts so `sync_visual_review_verdict.ps1` carries total, standard, and curated scope into release `summary.json` and `final_review.md`.
- Added `run_word_visual_release_gate.ps1` review task summary counts to `gate_summary.json` and `gate_final_review.md` so automation and reviewers can see total, standard, and curated review-task scope at a glance.
- Documented the `sync_visual_review_verdict.ps1 -RefreshReleaseBundle` provenance flow so release reviewers know which internal handoff files surface `reviewed_at` / `review_method` and why public `release_body.zh-CN.md` stays concise.
- Added visual review provenance sync for release gate and release-candidate final reviews so `reviewed_at` / `review_method` metadata survives verdict refreshes.
- Added release handoff, artifact guide, start-here, and reviewer checklist visual review provenance output for `reviewed_at` / `review_method` metadata while keeping those internal sign-off details out of public release notes.
- Added release handoff, artifact guide, start-here, and reviewer checklist review-note output for visual gate sign-off metadata while keeping free-form notes out of public release notes.
- Added release metadata bundle review-status output for smoke, fixed-grid, section/page setup, page-number fields, and curated visual regression verdicts.
- Added smoke and fixed-grid seeded visual verdicts to release-preflight `release_handoff.md` so the release handoff matches the rest of the metadata bundle.
- Added smoke and fixed-grid seeded visual verdicts to release-preflight `REVIEWER_CHECKLIST.md` so human review prompts match the rest of the release metadata bundle.
- Added smoke and fixed-grid seeded visual verdicts to release-preflight `START_HERE.md` and `ARTIFACT_GUIDE.md` so metadata entry points match the full release-note bundle.
- Added smoke and fixed-grid seeded visual verdicts to release-preflight `release_body.zh-CN.md` and `release_summary.zh-CN.md` so the release note bundle covers the full visual gate flow.
- Added `run_release_candidate_checks.ps1` passthrough for the visual gate `*-ReviewVerdict/-ReviewNote` parameters so release-preflight can seed same-run screenshot sign-off metadata and copy per-flow verdicts into `report/summary.json` and `report/final_review.md`.
- Added `run_word_visual_release_gate.ps1 -SectionPageSetupReviewVerdict/-SectionPageSetupReviewNote` and `-PageNumberFieldsReviewVerdict/-PageNumberFieldsReviewNote` support so those generated review tasks can be seeded with same-run screenshot sign-off metadata.
- Added `run_word_visual_release_gate.ps1 -CuratedVisualReviewVerdict/-CuratedVisualReviewNote` support so curated visual regression bundle review tasks can be seeded with screenshot-backed sign-off metadata in the gate summary and final review.
- Added `prepare_word_review_task.ps1 -ReviewVerdict/-ReviewNote` and `run_word_visual_release_gate.ps1 -FixedGridReviewVerdict/-FixedGridReviewNote` support so fixed-grid review tasks can be seeded with screenshot-backed sign-off metadata.
- Added `run_word_visual_release_gate.ps1 -SmokeReviewVerdict/-SmokeReviewNote` passthrough so the standard smoke flow can stamp same-run screenshot verdicts into smoke reports and the gate summary.
- Added `run_word_visual_smoke.ps1 -ReviewVerdict/-ReviewNote` support so screenshot-backed pass/fail/undetermined sign-off can be written directly to `review_result.json` and `final_review.md` with review metadata.
- Added `preview-template-schema-patch --output-patch` support so schema patch previews can copy an explicit patch file or generate a reusable left/right schema patch while reporting `output_patch_path` in JSON summaries for automation.
- Added template-schema patch preview and slot mutation helpers in the public API, including preview, replace-target, upsert-slot, remove-target, remove-slot, rename-slot, and update-slot operations.
- Added template-schema patch `update_slots` support in CLI patch files for targeted slot kind, required, and occurrence metadata changes without replacing full targets.
- Updated `build_template_schema_patch(...)` and `build-template-schema-patch` to emit `update_slots` for same-slot metadata drift and unique rename-plus-metadata drift, keeping generated patches smaller and more reviewable.
- Added a one-stop project template onboarding script that prepares schema candidates, temporary smoke manifests, render-data workspaces, completeness reports, and review checklists without mutating committed manifests by default.
- Added `convert_render_data_to_patch_plan.ps1` `output_patch_path` summaries and stricter render-data selector validation before generated patches are written.
- Added `export_template_render_plan.ps1 -TargetMode resolved-section-targets` plus `-ExportTargetMode` passthrough in the from-patch/from-data render wrappers so render-plan drafts can target effective `section-header` / `section-footer` references directly.
- Added `-ExportTargetMode` support to render-data workspace preparation, workspace validation, and workspace rendering so prepared workspaces can preserve effective section header/footer selectors end to end, including the generated render recommendation.

- Added numbering catalog export/import APIs and CLI automation for stable
  numbering governance, including catalog lint/check/diff/patch/import flows,
  baseline and manifest check scripts, and validation for definitions,
  instances, `lvlOverride`, and `startOverride` round-trips.
- Added style-numbering audit and repair improvements so CLI workflows can
  inspect, gate, plan, apply, and catalog-preload style numbering fixes while
  reporting safer command templates and post-apply cleanliness.
- Added content-control inspection, plain-text replacement, and template-schema
  slot support with `list_content_controls()` /
  `TemplatePart::list_content_controls()`,
  `replace_content_control_text_by_tag(...)` /
  `replace_content_control_text_by_alias(...)`,
  `inspect-content-controls --tag/--alias`,
  `replace-content-control-text --tag/--alias`, and
  `content_control_tag` / `content_control_alias` slots for schema
  export/validation/patch workflows across body/header/footer template parts.
- Added style refactor governance features for duplicate-style merge plans:
  `suggest-style-merges --confidence-profile recommended|strict|review|exploratory`,
  `--min-confidence <0-100>`, source/target suggestion filters,
  `--fail-on-suggestion`, gate diagnostic
  JSON fields, top-level `suggestion_confidence_summary`,
  `recommended_min_confidence`, merge restore
  dry-run / plan-only auditing, repeated `--entry`, source/target rollback
  filters, actionable restore suggestions, and issue summaries.
- Added render-data workspace guidance to the project-template smoke onboarding
  plan so newly discovered templates now include prepare/validate render-data
  commands, workspace paths, validation report paths, and Markdown/JSON review
  hints before manifest registration.
- Added repository assessment documentation in
  `docs/project_score_assessment_zh.rst` to capture the current project score,
  capability assessment, and maintainability priorities.

### Changed

- Refactored the top-level C++ test registration in `test/CMakeLists.txt`
  through a small helper while preserving the existing `unit` and `iterator`
  test behavior.
- Split the `featherdoc_cli` process entry point into a small
  `featherdoc_cli_main.cpp` wrapper while keeping the existing command
  implementation in `featherdoc_cli.cpp`.
- Extended semantic diff review-note fingerprints so comment anchor text changes are reported alongside comment body changes.
- Added `failure_rule_id` to release metadata docs checker JSON failures for stable CI aggregation.
- Extended release metadata docs checker diagnostics so whitespace failures include `failure_excerpt`.
- Extended release metadata docs checker diagnostics so whitespace failures report `failure_column_number`.
- Extended release metadata docs checker diagnostics so `tab_character` failures report `failure_line_number`.
- Linked the release policy documentation to the Chinese release metadata pipeline guide for maintainers updating gate, preflight, sync, and bundle metadata flows.
- Hardened word visual gate review task counting so empty standard or curated task placeholders are ignored in generated review scope totals.
- Hardened release preflight summary generation so incomplete visual review task counts are skipped before they enter `summary.json`.
- Hardened visual verdict sync so incomplete review task counts are dropped from release summaries and omitted from refreshed `final_review.md` output.
- Hardened release preflight review task-count rendering so incomplete visual gate metadata is omitted instead of producing blank counts in `final_review.md`.
- Hardened release metadata review task count rendering so incomplete release-summary metadata falls back to the gate summary instead of emitting blank counts.
- Mirrored `sync_latest_visual_review_verdict.ps1` release summary discovery metadata into selected release summaries and surfaced it in release `final_review.md` for artifact-only review handoffs.
- Added a release summary discovery section to `gate_final_review.md` so reviewers can see whether `sync_latest_visual_review_verdict.ps1` used an explicit summary, auto-detected one, or ran gate-only.
- Added `selected_release_summary_path` and `release_summary_discovery` metadata to `sync_latest_visual_review_verdict.ps1` gate summaries so automation can tell whether release artifacts were refreshed.
- Added deterministic release-summary discovery ordering so `sync_latest_visual_review_verdict.ps1` breaks equal timestamp candidates by path and keeps repeated syncs stable.
- Validated explicit `sync_latest_visual_review_verdict.ps1 -ReleaseCandidateSummaryJson` JSON before mutating gate summaries, preventing half-written sign-off state when the release summary is unreadable.
- Refactored release visual verdict metadata collection into a shared helper so release handoff, artifact guide, start-here, reviewer checklist, and release-note writers resolve standard and curated visual verdicts consistently.
- Updated release metadata bundle writers so curated visual regression entries use the current `review_verdict` field without accepting the removed `verdict` shape.
- Removed old README visual asset refresh source-bundle fallbacks so refreshed gallery images must come from the reviewed task-local evidence.
- Removed the visual regression bundle `contact_sheet.png` aggregate contact-sheet fallback; curated bundle review tasks now require `aggregate-evidence/before_after_contact_sheet.png`.
- Updated template schema patch generation to preserve slot source selectors in generated `remove_slots` and `rename_slots` entries, keeping content-control and bookmark-oriented schemas round-trippable.

- Updated README, Chinese README, Sphinx docs, current-direction notes, and
  feature-gap analysis to describe numbering catalog governance, content
  control inspection and plain-text replacement, style refactor confidence
  filtering, source/target
  suggestion filtering, and the remaining real-corpus confidence calibration
  work.

### Fixed

- Fixed MSVC unit-test compilation for existing UTF-8 literals by enabling
  `/utf-8` on `unit_tests` and using explicit UTF-8 byte literals for checkbox
  content-control fallback text.
- Fixed the template-table selector visual regression aggregate contact sheet
  filename so release-gate review task packaging finds
  `aggregate-evidence/before_after_contact_sheet.png`.
- Fixed CLI `--text-file` replacements to strip a leading UTF-8 BOM before
  writing section header/footer text, with CLI and section text multiline
  visual regression coverage.
- Fixed release preflight MSVC command launches to use UTF-8 code pages before
  running CTest so PowerShell render-plan tests can parse CLI JSON containing
  CJK text consistently.

### Tests

- Added PowerShell regression coverage for document skeleton governance,
  table layout delivery reports, and schema-approval onboarding summaries.
- Added revision authoring coverage for C++ APIs, CLI commands, in-place run revision flows, paragraph text range flows, and review mutation visual regression evidence.
- Added review comment anchor coverage for C++ APIs, CLI inspection/mutation flows, semantic diff, and review inspection/mutation visual regressions.
- Extended release metadata docs checker regressions to assert stable `failure_rule_id` values for structured failures.
- Extended release metadata docs checker regressions to assert failure excerpts for tab and trailing-whitespace failures.
- Extended release metadata docs checker regressions to assert column numbers for tab and trailing-whitespace failures.
- Extended release metadata docs checker regressions to assert line numbers for `tab_character` failures.
- Extended release metadata docs checker regressions to cover `missing_file`, `trailing_whitespace`, and `tab_character` structured failure kinds.
- Extended release metadata docs checker regressions to assert structured failure metadata for missing markers and UTF-8 BOM rejection.
- Extended release metadata docs checker regressions to verify quiet mode still writes JSON while suppressing the success marker.
- Extended release metadata docs checker regressions to assert portable summary JSON relative paths.
- Extended release metadata docs checker regressions to assert PowerShell environment fields in JSON summaries.
- Extended release metadata docs checker regressions to assert checker identity and UTC timestamp summary fields.
- Extended release metadata docs checker regressions to assert JSON schema version and count fields for passing and failing summaries.
- Extended release metadata docs checker regressions to assert `summary_json_path` for passing and failing summaries.
- Extended release metadata docs checker regressions to cover failed JSON summaries for missing markers and UTF-8 BOM rejection.
- Extended release metadata docs checker coverage to assert JSON summary output and UTF-8 without BOM encoding.
- Added focused regression coverage for the release metadata docs checker, including missing checklist markers and UTF-8 BOM rejection.
- Documented the release metadata docs checker in the maintenance checklist so doc-only changes have a focused validation path.
- Updated release note bundle visual verdict metadata coverage to skip the material safety audit while preserving generated artifact assertions.
- Optimized release note bundle visual verdict metadata assertions with cached file reads to reduce Windows CTest timeout risk.
- Added README visual asset refresh coverage to reject missing task-local evidence even when source manifests point to older evidence bundles.
- Added visual regression bundle review-task coverage to require `before_after_contact_sheet.png` and reject old aggregate `contact_sheet.png`-only bundles.
- Added word visual gate review task-count helper coverage for dictionary and object-shaped task metadata with empty placeholders.
- Added release preflight helper coverage for complete versus incomplete visual review task-count metadata.
- Extended visual verdict sync coverage to verify incomplete review task counts do not survive release-summary refreshes.
- Added release preflight review task-count coverage so incomplete visual gate summaries do not render empty count lines in `final_review.md`.
- Added missing visual review task-count coverage so incomplete release metadata without `review_task_summary` stays clean instead of rendering empty count lines.
- Added release `final_review.md` assertions for explicit, auto-detected, and `-SkipReleaseBundle` release summary discovery metadata.
- Added gate final-review assertions for release summary discovery metadata, including explicit, auto-not-found, and `-SkipReleaseBundle` paths.
- Extended `sync_latest_visual_review_verdict_curated_visual_bundle_test.ps1` to verify `-SkipReleaseBundle` still syncs release summaries while leaving release-note bundle files untouched and marking `release_bundle_refresh_requested=false`.
- Added release-summary discovery metadata assertions for explicit, auto-detected, and gate-only `sync_latest_visual_review_verdict.ps1` runs.
- Added equal-timestamp release-summary discovery coverage for the path tie-breaker used by `sync_latest_visual_review_verdict.ps1`.
- Added latest-match release-summary discovery coverage so `sync_latest_visual_review_verdict.ps1` refreshes the newest valid matching summary when multiple candidates point at the same gate.
- Added malformed-only release-summary discovery coverage so `sync_latest_visual_review_verdict.ps1` continues gate-only synchronization without writing release artifacts when no valid matching summary exists.
- Added auto-discovery coverage so `sync_latest_visual_review_verdict.ps1` skips malformed release-summary candidates and still refreshes the matching valid release bundle.
- Added missing explicit release-summary coverage so `sync_latest_visual_review_verdict.ps1` reports absent `-ReleaseCandidateSummaryJson` paths before gate summaries or release artifacts are written.
- Added malformed explicit release-summary coverage so `sync_latest_visual_review_verdict.ps1` reports unreadable `-ReleaseCandidateSummaryJson` files before gate summaries or release artifacts are written.
- Added malformed latest-task pointer coverage so `sync_latest_visual_review_verdict.ps1` reports the unreadable JSON path before gate inference or audit artifacts are written.
- Added `sync_latest_visual_review_verdict_unsupported_source_kind_test.ps1` to verify unsupported latest-task `source.kind` values fail clearly before gate inference or audit artifacts are written.
- Added `sync_latest_visual_review_verdict_missing_source_path_test.ps1` to verify latest-task pointers without `source.path` fail clearly before gate inference or audit artifacts are written.
- Stabilized `sync_latest_visual_review_verdict*` regressions with isolated short `output/` run directories so repeated CTest runs stay within the 60-second test budget.
- Added `sync_latest_visual_review_verdict_conflicting_gates_test.ps1` to ensure mixed latest-task pointers from different visual gates fail before mutating summaries or audit artifacts.
- Added `sync_latest_visual_review_verdict_no_release_summary_test.ps1` to verify the shortest sign-off helper updates only the gate when no matching release-candidate summary is found.
- Extended `sync_latest_visual_review_verdict_test.ps1` to cover auto-detected release summaries, automatic release-bundle refreshes, and public release-body provenance filtering.
- Extended `sync_visual_review_verdict_section_page_setup_test.ps1` to cover `-RefreshReleaseBundle` provenance refreshes and assert public release-body notes stay free of operator-only metadata.
- Extended visual verdict sync regression coverage to verify review provenance is copied into gate summaries, release summaries, and final reviews.
- Extended release metadata bundle regression coverage to verify visual review provenance is emitted only in handoff-oriented artifacts.
- Extended release metadata bundle regression coverage to verify visual review notes are emitted only in handoff-oriented artifacts.
- Extended release note bundle regression coverage to verify visual review-status metadata is rendered beside verdicts.
- Updated release visual verdict metadata consistency coverage to pin the shared helper and its generated bundle behavior.
- Added release note bundle fallback coverage for visual gate `review_verdict` metadata across handoff, guide, checklist, start-here, and Chinese release-note outputs.
- Added release visual verdict metadata consistency coverage so release handoff, artifact guides, reviewer checklist, release notes, and preflight summaries keep smoke, fixed-grid, section/page setup, page-number, and curated visual verdict fields aligned.
- Added CLI regression coverage for `preview-template-schema-patch --output-patch`, including patch-file copy output, left/right schema generated output, and JSON `output_patch_path` reporting.
- Added unit coverage for high-level template schema mutation helpers, including preview-only summaries, target replacement, slot occurrence updates, source-aware slot rename, and target/slot removal.
- Added unit and CLI regression coverage for template-schema `update_slots` patch application, parse errors, preview summaries, output-patch serialization, generated patch output, generated occurrence-clear updates, rename-plus-occurrence-clear updates, source-aware rename-plus-update patch generation, ambiguous rename fallback behavior, cross-source rename fallback behavior, cross-target rename fallback behavior, and changed target identity replacement.
- Split shared CLI test support and style-focused CLI coverage into dedicated helpers/files so the full CLI suite can keep focused regression coverage without duplicating harness code.
- Added PowerShell coverage for the project template onboarding workflow.
- Added PowerShell regression coverage for render-data conversion summary paths and malformed render-plan selector rejection.
- Added PowerShell regression coverage for resolved section header/footer render-plan export and from-data section header/footer rendering.
- Added PowerShell regression coverage for resolved section header/footer workspace preparation, workspace validation inference, workspace rendering, and Word-backed visual review.

- Added unit and CLI coverage for numbering catalog import/export, catalog
  patch/lint/diff/check flows, style-numbering repair with catalog preload,
  content-control API/CLI inspection and replacement, duplicate-style suggestion confidence
  summaries, recommended confidence profile, min-confidence filtering,
  source/target suggestion filtering,
  suggestion gate exit-code and JSON diagnostic behavior,
  merge restore dry-run/selection behavior, and the
  new PowerShell catalog and
  onboarding-plan scripts.


## Historical archives

- [1.9.0](docs/changelog_archive_1.9.0.md)
- [1.8.0 and earlier](docs/changelog_archive_1.8.0_and_earlier.md)
