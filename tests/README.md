# Testing AIKernel

Run `make test` from the repository root for the established release gate. Use
`make -C tests inventory` to see the modules that contribute tests. Unit test
source can live next to the implementation when Kbuild or an existing fixture
requires that layout. The catalog records where the active test runs; the B7-2/B7-3 greeter,
first-boot guide and fbterm splash suites are registered as `standalone` rows.

| Domain | Entry point | Environment |
| --- | --- | --- |
| Whole userspace and six C SME suites | `make test` | Linux builder with the project fixture data |
| Text console and OCC | `make -C tests console` | Linux PTY; test-only user and state fixtures |
| Native GUI in Chinese and in English, and OCC observation | `make -C tests desktop BUILD_DIR=/absolute/empty/dir` | Linux builder with FreeType, PNG, Rime and test font assets |
| Frames of the desktop in both languages, with the commit that drew them | `make -C tests desktop-frames BUILD_DIR=/absolute/dir FRAMES_OUT=/absolute/new/dir` | Same as the GUI row; `FRAMES_OUT` must be absolute and is never edited by hand |
| Optional X11 worker | `make -C tests x11 BUILD_DIR=/absolute/dir XVFB=/path/to/Xvfb` | Same as GUI, plus X11/Xtst and the Xvfb fixture |
| Web desktop pieces: the daemon under the seat, and seven benches on it | `make -C tests web-demo` | Linux builder, an isolated HOME; never the real `~/.occ` |
| The write side of the netlink command | `make -C tests ai-runtime` | Linux builder; two programs, no AI kernel needed |
| The act door of the API, closed by default | `make -C tests api-act` | Linux builder; the program is written into `tests/api/` |
| The catalog of the models against its snapshot, and the chat catalog test | `make -C tests catalog BUILD_DIR=/absolute/dir` | Linux builder; `BUILD_DIR` outside the tree |
| The tests of one module | `make -C <module> test` (the entry of each module is in its Makefile) | Linux builder |
| Factory manifests | `make -C tests packaging` | Linux builder, synthetic factory trees |
| Per-file image manifest of an ISO and reconciliation with an installed machine | `python3 tests/packaging/image_manifest.py from-iso\|collect\|compare` | Linux builder for the tables; synthetic trees only, no ISO needed |
| Installer and first boot | `AIK_ISO_INPUT=/absolute/system.iso AIK_BOOT_STATE=/tmp/new-test-state python3 tests/packaging/edition_acceptance.py` | L1 serial QEMU rig and disposable disk, exclusive |
| Kernel KUnit | `kernel/framework/test/Makefile` and `CONFIG_AIKERNEL_KUNIT_TEST` | Kernel build and guest with the project Kconfig |
| Tree and factory OCC capabilities | `make check` | Git checkout, no build |

`make -C tests desktop` is the desktop's words in both languages. `desktop-zh`
is the GUI row as it always ran, every preview started in Chinese
(`AIK_TEST_LANG=zh`); both tiers also run `test-label-wrap`,
`test-lang-follow` and `test-settings-lang`. `desktop-en` runs the same
suites a second time with `AIK_TEST_LANG=en` (`desktop-en-suites`:
`frame_input.py` starts every preview in English and points the language
files of the machine away), then at the end of that list `test-en-layout`
(`tests/desktop/native/test_en_layout.py`: a row the desktop ends in an
ellipsis in English has to be on its list, and every line of the list has
to be hit still, so the list can only shrink), then `desktop-en-words`,
the walk of `tests/desktop/native/test_english_words.py`.
The walk fails while, in English, the desktop cuts one of its own words with an
ellipsis, draws one in Chinese, or draws a page differently after a switch of
the language while it runs from how it draws it when it starts in that
language. Its tables (`fit.tsv`, `cut-zh.tsv`) and a frame for every stop are
in `BUILD_DIR/english-words/out`. The walk is taken under a preview that
carries the probe `english_words_probe.c`, built in `BUILD_DIR/english`; no
other target uses that preview.

Use the GUI and X11 targets in sequence when they share a build directory.
Systemd user-service and framebuffer hardware tests have separate rig entry
points. Capture the base commit, environment, exact command, status and evidence
at each migration boundary. Paths in the catalog are repository-relative.

## The image manifest

`tests/packaging/image_manifest.py` keeps a per-file table (path, type, mode,
uid, gid, link target, size, sha256) of an AIKernel image and reconciles two
such tables. The output carries no clock value and no machine path, so two
runs over the same ISO or the same tree are byte-identical. One usage per
line:

- `python3 tests/packaging/image_manifest.py from-iso <system.iso> --out <table.tsv>`
  extracts `/rootfs-factory.tar` with `compare_rootfs.extract_iso` and scans it
  with `compare_rootfs.scan` (the edition-comparison gauge, not a second one).
- `python3 tests/packaging/image_manifest.py collect --root <dir> --out <table.tsv>`
  walks a directory tree (a staged root or the mounted disk of a suspended
  machine) read-only and writes the same columns, sorted by path.
- `python3 tests/packaging/image_manifest.py compare <a.tsv> <b.tsv> [--expect <rules.tsv>] [--out-txt <file>] [--out-tsv <file>]`
  reports only-a, only-b, meta (type/mode/uid/gid), content (sha256) and link
  differences; every difference must match a rule of
  `tests/packaging/image_manifest_rules.tsv` (read when `--expect` is not
  given), a difference no rule matches fails with exit 1.
- `ssh root@machine sh -s -- < tests/packaging/image_collect.sh > image.tsv`
  collects the machine table in place; the script only uses busybox applets,
  writes nothing on the machine and prunes every mount that is not the root
  filesystem. `sh tests/packaging/image_collect.sh --root <dir>` collects a
  plain tree instead (self-test). Secret files (API token, SSH host keys,
  console gate credentials, user `.ssh`, password databases) are recorded as
  path and size only; their sha256 column is `-`.

## The catalog

`tests/catalog.tsv` has one row for every folder or file that holds tests. Its columns are
`domain`, `path`, `tracked_items` and `kind`; `make -C tests inventory` prints it.

- `tracked_items` is the number of files git tracks under `path`
  (`git ls-files -- <path> | wc -l`). A folder row counts every file beneath it, test or
  fixture; a file row is always 1.
- Every test-related file -- a test program, a fixture, a bench script, and the three files
  of this folder -- lies under exactly one row. A folder row covers the file rows beneath
  it, so those are not listed again.
- `kind`: `module` is a folder of the tests of one module; `standalone` is a test program,
  bench or fixture that is not under a folder row -- it has an entry of its own, or its
  header says how it is run by hand; `selftest` is the `--selftest` of a tool that ships;
  `legacy` is a test-related file that no entry runs and that stays where it is until the
  governance task book rules where it goes; `infra` is the three files of this folder.
- A change that adds, moves or removes a test-related file updates the catalog in the same
  commit.

No gate counts the catalog yet. Until one does, the one who makes such a change runs the
inventory generator of the governance inventories (`make_map.py --repo <repo> --rev <commit>
--out <dir>`, outside the tree) and reads its list of the test-related files that no row
names; the list has to be empty.
