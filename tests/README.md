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
| Native GUI and OCC observation | `make -C tests desktop BUILD_DIR=/absolute/empty/dir` | Linux builder with FreeType, PNG, Rime and test font assets |
| Optional X11 worker | `make -C tests x11 BUILD_DIR=/absolute/dir XVFB=/path/to/Xvfb` | Same as GUI, plus X11/Xtst and the Xvfb fixture |
| Factory manifests | `make -C tests packaging` | Linux builder, synthetic factory trees |
| Installer and first boot | `AIK_ISO_INPUT=/absolute/system.iso AIK_BOOT_STATE=/tmp/new-test-state python3 tests/packaging/edition_acceptance.py` | L1 serial QEMU rig and disposable disk, exclusive |
| Kernel KUnit | `kernel/framework/test/Makefile` and `CONFIG_AIKERNEL_KUNIT_TEST` | Kernel build and guest with the project Kconfig |
| Tree and factory OCC capabilities | `make check` | Git checkout, no build |

Use the GUI and X11 targets in sequence when they share a build directory.
Systemd user-service and framebuffer hardware tests have separate rig entry
points. Capture the base commit, environment, exact command, status and evidence
at each migration boundary. Paths in the catalog are repository-relative.
