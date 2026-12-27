# Replace British English spellings with American English ones

**Completed:** 2026-12-26

**Source:** conversation, 2026-12-26

## What was done

The British spellings in this project's own prose were replaced with the American ones
of github.com/billsix/runClaudeInContainer
`tasks/reference/american-english-spelling.md`. The maintainer asked for the task in
every project and then for it to be done (William Emerison Six <billsix@gmail.com>,
2026-12-26).

- **Changed:** 25 files, 51 words. By top-level folder: tasks 42, smc 5, (top level) 3,
  tools 1.
- **Most frequent:** behaviour 12, colour 7, colours 6, initialise 2, initialised 2,
  centre 2, normalises 2, uninitialised 2, initialises 1, centres 1, grey 1, analysing
  1, normalising 1, behaviours 1, analysed 1, artefact 1, honourable 1, serialised 1,
  travelling 1, serialise 1, honoured 1, initialisation 1, relabelled 1, honours 1.
- **Searched:** `.`; left out: `third_party`, `third_party/cegui`,
  `third_party/pugixml`. `third_party/` is other projects' code. The folders with a
  `.clang-format` that turns formatting off are third-party: `third_party/cegui`,
  `third_party/pugixml`. Never searched: `tasks/archive/`, `tasks/review/`, vendored
  Emacs packages, patches and license texts.

## What counts as prose

Markdown, reStructuredText and Org text outside code spans and code blocks, and the
comment lines of source files. A word was left alone when it touched a character that
joins the parts of a name, a path, a flag or a call, when it was in mixed case
(`wxColour`), or when it sat in a link or a slug.

## Left as it was

- **Identifiers and code** (open question 1, decided as recommended: prose only). Still
  spelled the British way in names and strings, most frequent first: `colour` (192),
  `colours` (64), `colourproperty` (59), `settextcolours` (39), `m_initialised` (30),
  `normaltextcolour` (29), `centrealigned` (28), `disabledtextcolour` (18),
  `colourrectproperty` (13), `horzcentred` (13). Renaming them is a change to the code,
  and for a published name a breaking one.
- **Docstrings and trailing comments.** Only whole comment lines were read.
- **Anchors.** A heading that changed has a new anchor; links to the old one were not
  looked for.

## Method and checks

- `tasks/adhoc/american-english-spelling-sweep/fix.py`, removed with this record's
  archive commit. Second run: no file changed.
- Changed Markdown: rewrapped with `mdformat`.
- Changed Python: none changed. Other source files: every one has as many lines added as
  removed, comment lines only.
- **Not run:** this project's own format gate and tests. The change is words inside
  comments and documents, none longer than the word it replaced.
