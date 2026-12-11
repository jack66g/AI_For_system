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
| Factory manifests | `make -C tests packaging` | Linux builder, synthetic factory trees |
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
