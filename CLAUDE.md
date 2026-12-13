# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this repository is

Teaching material for an Operating Systems class (2nd year, 1st semester, 4-year technical bachelor programme), 12 lectures and 12 lab sessions of 100 minutes each, plus take-home assignments.
The practical part is C on Linux, aimed at the lower layers of the software stack: the C library, system calls, memory, linking, debugging.
There is no application to build — the deliverables are exercise directories (source + `Makefile` + `README.md`) and the website and lab archives generated from them.

AI use is discouraged *for students during the lab*; the point is that they write and build the programs by hand.
Content written here has to leave them something to do.

## Content layout

Everything published lives under `content/`, one directory per part of the class, shown in the order of `SECTION_ORDER` (`scripts/sessions.py`):

* `content/info/` — how the class is run: rules and grading, how the lab works (the student-facing guide), and resources (VM setup with QEMU and UTM).
* `content/lectures/` — the lectures.
* `content/labs/` — the labs.
* `content/assignments/` — the take-home assignments (`elf-loader/`, `mini-libc/`, `minishell/`), each a C project with `src/` to fill in and `tests/` that grade it.
* `content/extra/` — additional material.

Inside a section, each session lives in two sibling directories:

* `NN-<session-name>-live/` — what is used while the session runs. For a lab: skeletons with `TODO` markers, task descriptions, hints; never a complete solution. For a lecture: a one-pager with the plan of the lecture and the points to capture.
* `NN-<session-name>-full/` — reference solutions, full explanations, reference command output, and the `prompt.txt` notes the exercises were generated from. Used by students after the session and by assistants before it. A lecture's `-full/` half holds subdirectories exactly the way a lab's does, and the site renders them the same way.

The website publishes the two halves as two separate views, and the view is the first part of the URL, so `content/labs/01-software-stack-live/` is served at `/live/labs/01-software-stack/` and its `-full/` sibling at `/full/labs/01-software-stack/`.
A section with no halves (`info/`, `assignments/`, `extra/`) stays at the top level: `content/assignments/` is `/assignments/`.

Inside a **lab** session, the directory-name prefix is the task type, and it is load-bearing (the site and the archives key off it, and so do the README conventions below):

* `demo-<name>/` — solved together with the teaching assistant at the start of the session.
* `NN-<name>/` — core exercise, solved individually or in teams, in numeric order.
* `bonus-<name>/` — optional; for students who finish early, or as homework.

A demo or a bonus task may be numbered too, `demo-01-<name>/` and `bonus-01-<name>/`, as in session 08, where the titles carry the number as well (`Demo 01:`, `Exercise 01:`, `Bonus 01:`) and each task README names its directory in a `**Directory**:` line under the tools.
The type is still the prefix; the number only orders the task among its kind.

A **lecture** session is laid out by kind rather than by task type, and both halves use the same three directories:

* `media/` — the figures the READMEs and the slides show, one subdirectory per part of the lecture (`02-software-stack/`, `03-kernel/`, …).
  Excalidraw drawings are committed as the PDF the tool exports plus an SVG converted from it by `scripts/gen_media.sh`; draw.io drawings keep their `.drawio` source beside the SVG.
  The SVG is what a README points at, because a browser will not show a PDF through an `![...]()`.
* `demos/` — the programs demonstrated during the lecture, numbered to match the parts.
  In lectures 01 and 02 the sources live in the `-full/` half and there is exactly one copy of each; the `-live/` half holds only the command sheet for each demo — what to type, and the question to put to the room.
  From lecture 03 on, the `-live/` half carries its own copy of the sources too, next to the command sheet, so that nothing used in the room points at the other half (`dev/expand-lecture-03-content-prompt.txt`: easy access over no duplication).
  Edit a demo in `-full/` and copy it over; the two copies are meant to be identical.
* `STORYLINE.md` (`-full/` only, from lecture 03 on) — the planned narrative of the live delivery, numbered, with the storyline figure.
  The same list is repeated in the `-live/` README under *Storyline / Narrative*, which is what the website shows, since only `README.md` files become pages.
* `slides/` — one Quarto deck (`*.qmd`), rendered to reveal.js by `scripts/render_slides.sh` and published with the website.
  The `-live/` deck is minimal (at most 15 slides: diagrams, demo results, questions); the `-full/` deck follows the session `README.md` with the detail filled in.
  `make` in a `slides/` directory renders the HTML, `make pdf` renders the same deck through beamer.
  Rendered decks are generated and are not committed.

Pacing, which demos to run live and what to cut go in the lecture's `-full/INSTRUCTOR.md`, never in a `-live/` README.

Every task directory is freestanding: no symlinks, no shared Makefile fragments, so it survives being unzipped on its own.
Per-exercise `.gitignore` lists only the binaries that task builds — object files and the like are already covered by the top-level `.gitignore`.

Per task, up to four Markdown files, with a strict division of labour:

| File | `-live/` | `-full/` |
| --- | --- | --- |
| `README.md` | the task | the tutorial |
| `FURTHER.md` | optional extensions, questions, discussion points | same, with answers |
| `INSTRUCTOR.md` | never | notes for whoever runs the session |
| `prompt.txt` | never | the note the exercise was written from (excluded from student archives) |

## README conventions

Session-level `README.md` (both directories): learning objectives, prerequisites and required tools, and a task-order table (order, task, type, objective).

Exercise `README.md` in `-live/`:

```text
# <Exercise|Bonus>: <Title>

**Tools:** GCC, GDB, Valgrind

## Goal            (1-3 sentences: what you will be able to do afterwards)
## Background      (only what is needed; link out for more)
## Your Task       (numbered, checkable)
## Build & Run
## Check Your Work
```

Demo `README.md` in `-live/` is deliberately minimal: a short paragraph on the aim, and a note that the work is done together with the teaching assistant on the files in the directory.

Exercise `README.md` in `-full/` is a tutorial: Goal, Background, Build & Run, Results and Explanations, Going Further, References.
Sections may be dropped where they do not apply.

Rules that are easy to violate, all of them deliberate:

* Keep a `-live/` exercise README under ~80 lines. Reading time is time not spent working. Go over only when it earns it.
* **No expected output** in *Check Your Work*. Describe what the output should look like and what to reason about, so students interpret it and take it to the teaching assistant instead of pattern-matching.
* **No *Going Further* section** in a `-live/` README — that content belongs in `FURTHER.md`.
* **Do not link to `FURTHER.md`** from a `-live/` README either; students should not feel obliged to open it.
* **No time budgets** anywhere in student-facing files, and no "After the session" section. Groups and assistants move at different paces. Time estimates and pacing advice go in `INSTRUCTOR.md`.
* Anything addressed to the teaching assistant — pacing, which demo to pick, what students get wrong — goes in `INSTRUCTOR.md`, not in a `README.md`.

## Markdown style

`dev/content-rules.md` is the source of truth and `.markdownlint-cli2.jsonc` enforces most of it. The two that a linter cannot catch and that matter most:

* **One sentence per line.** A four-sentence paragraph is four lines, each starting at column zero (indented to match, inside a list item). This keeps diffs readable.
* Shell commands use ```` ```console ````, not ```` ```bash ````; `bash` is only for actual shell scripts. Every fenced block gets a language; use `text` when nothing fits.

Also: `*` for unordered lists, `1.` for *every* ordered item, blank line around lists and fences, no trailing whitespace.

## Commands

```console
npx --yes markdownlint-cli2@0.23.2 "**/*.md"    # add --fix <file> to repair one file
git ls-files -z '*.sh' '*.bash' | xargs -0 shellcheck
```

Never pass `--fix` without naming files: the config deliberately has no `globs` key, but a bare glob would rewrite the whole tree.

Building an exercise is `make` inside its directory; most also have `make test`, `make bench`, `make run` or similar — read the `Makefile`, they differ per task.

Site and archives:

```console
pip install -r dev/requirements.txt
./scripts/render_slides.sh        # content/**/slides/*.qmd -> self-contained HTML
./scripts/gen_media.sh            # content/**/media/*.pdf -> SVG, committed
mkdocs serve                      # http://localhost:8000, rebuilds on change
mkdocs build                      # into _site/
python3 scripts/gen_zip.py        # student archives into archives/ (git-ignored)
```

`render_slides.sh` needs Quarto and has to run before the site is built, because `gen_pages.py` publishes whatever decks are on disk when it walks `content/`; the Pages workflow does both in that order.
`gen_media.sh` needs `pdftocairo`, and its output is committed, so building the site needs neither tool.

Outside `content/`:

* `INSTRUCTOR.md` (top level) is the checklist for whoever runs a session, before, during and after it; per-session and per-task `INSTRUCTOR.md` files hold the specifics.
* `scripts/check-prerequisites.sh` checks a machine against the tools each lab session lists, one `check_session_NN()` function per session, called from a list near the end of the script; a session added, or a tool added to a session README's prerequisites, needs a matching change there.
  Lab READMEs tell students to download and run it.
  (`LAST_SESSION` in it is unused, which shellcheck flags.)
* `vms/` builds the student VM (Ubuntu 26.04, VirtualBox) with Packer and Ansible: `make` in `vms/` builds for the host architecture.
* `dev/` holds the authoring notes: the style rules, the layout specifications, and the `*prompt*.txt` instructions that past edits were made from.

The default branch is `main` (it used to be `master`, and links in some READMEs, such as the `check-prerequisites.sh` URLs in labs 02 and 04, still say `master`).

C style is the Linux kernel's `checkpatch.pl`, fetched by `.github/workflows/lint.yml`; only lines a push or PR changes must be clean, the rest of the tree is reported in the run summary.

## Generation pipeline

`scripts/sessions.py` defines what a section, a session and a task are; `gen_pages.py` (website, via `mkdocs-gen-files` + `mkdocs-literate-nav`) and `gen_zip.py` (student archives, published to the `lab-archives` branch) both ask it, so the two can never disagree.
Nothing is stored: pages and navigation are discovered by walking `content/` at build time, so adding a section, a session or a task means creating the directory and writing its `README.md`, nothing else.

* The website is two views of `content/`, not one tree: `/live/<section>/<session>/…` and `/full/<section>/<session>/…`, with the variant suffix dropped from the URL because the view already says which half it is.
  Both halves are published — `-full/` is what students read after the session — but never listed side by side: `navigation.tabs` makes each view a tab, so a page's sidebar and generated lists hold only its own view.
  The tab bar is the one place both appear, and a deliberate cross-reference in prose (each `-full/` README points at its `-live/` half) still links across.
  `site_tree()` in `sessions.py` does the splitting; `gen_pages.py` keeps a map of every published directory to its URL, which is what link rewriting goes through.
* Lectures and labs are the same thing to the generator. A `-live/` lecture that is only a one-pager is a session with nothing below it; the moment subdirectories are added to a `-full/` lecture they render exactly like a lab's exercises.
* A session brings its assets with it. Everything below it whose suffix is in `ASSET_SUFFIXES` (`sessions.py`) — the SVGs under `media/`, the decks rendered into `slides/` — is copied into the site at the path it has below the session, so a relative link from a README to a figure is left exactly as written rather than rewritten.
  Anything else (a `.c` file, a `Makefile`) has no page and is linked to on GitHub, as before.
  `old/` is in `EXCLUDED_DIRS`: it is the staging area a session keeps while it is being rewritten, and it is published no more than it is linted.
  `util/` and `utils/` are too, which is why `content/assignments/minishell/util/` (the parser) gets no page.
* A section or session `README.md` that is still only a title gets a generated list of what is below it — only of the view being built — and one with a level-two heading anywhere in it is left alone, which is why the lab session pages keep their own task table.
  A section README is rendered once per view it has sessions in.
* READMEs are written in CommonMark list indentation (2 spaces under `*`, 3 under `1.`), which GitHub and markdownlint expect; `normalize_lists()` in `gen_pages.py` re-indents them to the 4 spaces Python-Markdown needs.
  Do not "fix" a list that renders wrong on the site by re-indenting the source; fix the converter.
* `gen_zip.py` packs `content/labs/*-live/` and nothing else (`ARCHIVE_SECTION`, `ARCHIVE_VARIANT` in `sessions.py`), only git-tracked files, and drops `prompt.txt` / `*-prompt.txt`, so a stray `.o` or a solution note never reaches students.
  `is_reference()` is the second line of defence: packing aborts outright if a path below a `*-full/` directory, or a `solutions/` one, ever reaches an archive.
  This is what keeps session 05's flags and exploits out of what ships; run `unzip -l` on an archive before handing it to anyone regardless.

See `scripts/README.md` for the details.

## State of the content

Labs 01–10 and lectures 01–10 are written; labs 11–12 and lectures 11–12 are skeleton directories holding nothing but a `README.md` with a title.
The three assignments and the `info/` pages are written; `extra/` is only a title.
`dev/restructure-sessions.txt`, `dev/restructure-sessions-2.txt` and `dev/extra-prompt-restructure.txt` are the specifications of the layout, and they are the authority when this file is ambiguous.
Use `content/labs/01-software-stack-*` as the model for everything.

* Session 05 (`content/labs/05-memory-security-*`) is a CTF session: `-live/` holds the public challenge files (`chall.c`, `chall`, task README), and `-full/<task>/` holds the write-up plus the whole `build`/`publish`/`deploy`/`solve` Docker pipeline, the `flag`, and the reference `exploit.py`.
  The flags and exploits are the one piece of secret material inside a task tree — see `content/labs/05-memory-security-full/INSTRUCTOR.md` before touching the archive tooling.
  They are safe on the website because only `README.md` files become pages and only the suffixes in `ASSET_SUFFIXES` are copied alongside them, so a `flag` file is neither.
* Session 08 (`content/labs/08-concurrency-*`) is built of challenges: in each task a prebuilt `chall` runs the functions of a shared library that the student repairs, and prints an encrypted flag when the library is right.
  `-live/<task>/` holds `chall`, its source with the key taken out of `flag.h`, the header and the broken library; `-full/<task>/` holds the reference library, the complete `flag.h`, the `flag`, and `make test`.
  The live executables are produced from the full half by `content/labs/08-concurrency-full/utils/publish.sh`, and `flag.h` by `utils/gen_flag.py`; see that session's `INSTRUCTOR.md` before changing a `chall.c`, a header or a flag.
* Session 09 (`content/labs/09-io-interface-*`) is back to ordinary coding exercises, numbered within each kind as in session 08 (`demo-01-xxd/`, `01-copy-file/`, `bonus-01-tr/`).
  Its skeletons are nearly empty on purpose: they check the arguments and describe each step in a `TODO`, and the variables, calls and checks are the student's; every reference solution has a `test.sh` that compares it with the system's own tool (`xxd`, `tac`, `tail`, `tr`, `stat`).
  `04-persistent-db` starts from the reference solution of session 07's `bonus-synchronized-db`.
* Session 10 (`content/labs/10-pipes-redirection-*`) follows session 09's layout, with fuller skeletons: the demos and the core exercises have to fit in 80–90 minutes, so everything that is not about pipes and redirection is given, and the per-task estimates are in the session `INSTRUCTOR.md`.
  It has no pipeline between two commands (`a | b`) on purpose, since that is the core of the minishell assignment.
  `bonus-01-nohup/test.sh` makes a terminal with `script`, and skips those checks where it cannot.
* Lecture 01 (`content/lectures/01-software-stack-*`) is the model for a lecture, the way lab 01 is the model for a lab: seven parts, seven demos, fifteen figures, and a deck in each half.
  Its `-full/old/` staging directory has been harvested and deleted.
* Lecture 02 (`content/lectures/02-os-types-interface-*`) follows the same layout; its demos are grouped into subdirectories per part (`02-os-interface/syscalls/`, `04-optimize-os-interface/sendfile/`, …), and the `-live/` half mirrors them with a command-sheet `README.md` each.
* The vendored printf lives at `content/labs/02-os-interface-live/bonus-printf/utils/printf`, and the `VENDORED` path in `.github/workflows/lint.yml` points there so checkpatch skips it.
  It sits under a `utils/` directory, which is in `EXCLUDED_DIRS` (`scripts/sessions.py`), so it is packed into the `bonus-printf` archive as support code but gets no website page and no navigation entry of its own.

## Third-party content

Two trees are imported as-is and are not ours to reformat, and both are excluded from markdownlint (and the first from checkpatch):

* `content/labs/02-os-interface-live/bonus-printf/utils/printf/`, the mpaland printf implementation
* `content/lectures/01-software-stack-full/demos/06-software-interaction/docker-wordpress-nginx/`, the WordPress Compose setup the interaction demo runs

The rule, from `dev/questions.md`: small files students are expected to read and modify get reformatted to our style; large files they only use, and anything tracking an upstream that is periodically re-synced, stay as they are.
