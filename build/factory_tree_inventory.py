#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""ENG-05: read-only component inventory of a factory rootfs tree.

Tree charter 1.5 (docs/architecture/engineering/tree-charter.md): every byte shipped in the factory
image has to be explained by a recipe, a lock list or a package list.  This
tool walks a factory tree read-only, attributes every node to one of seven
component classes, prints a summary and (with --tsv) writes one row per path.

  factory_tree_inventory.py --root DIR --repo DIR [--tsv FILE] [--out FILE]
  factory_tree_inventory.py --selftest

Read-only contract: nothing is created, removed or modified inside --root or
--repo.  The only writes go to the files named by --tsv / --out, and those
may not lie inside --root or --repo.  Importing the manifest module never
leaves a __pycache__ behind (bytecode writing is switched off).  The output
carries no clock value and no machine path and renders timestamps in UTC,
so two runs over an unchanged tree are byte-identical.

Classes
  1 kernel-frozen      pieces of the frozen kernel (module tree, /boot, firmware)
  2 distro-base        dpkg-registered files plus what distro maintainer scripts generate
  3 third-party        prebuilt third-party binaries and data
  4 first-party        AIKernel's own pieces, in or out of the factory manifest
  5 build-generated    runtime state, caches, backups, device nodes
  6 suspected-residue  should not ship; every rule of this class states its evidence
  7 unknown            not enough evidence yet

How a node is attributed (first hit wins)
  a. dpkg database under /var/lib/dpkg/               -> 2/dpkg-metadata
  b. an explicit rule in RULES                        -> class of the rule
  c. path listed in packaging/factory/factory_manifest.py         -> 4/manifest
  d. path tracked under factory/ in the repo          -> 4/repo-overlay (DRIFT on byte mismatch)
  e. path registered by dpkg (.list + .conffiles)     -> 2/dpkg-registered
  f. bytes identical to a tracked repo blob           -> 4/repo-content
  g. bytes identical to a dpkg package file (md5)     -> 2/dpkg-content-copy
  h. otherwise                                        -> 7/unknown
d comes before e on purpose: a distro conffile the project rewrites and
tracks under factory/ is the project's copy (flag DPKG-CONFFILE), not a
pristine package file.

"Formerly unattributed" is the set the first inventory round counted as
unattributed (neither dpkg list, dpkg metadata, manifest entry, factory/
overlay nor one of the three third-party trees it knew).  It is reported
per class so that its total reconciles with that round.  The column
`former` marks those rows.

A file shorter than MIN_EVIDENCE_BYTES cannot prove its origin by content
alone.  It still counts as repo content when its tree directory is already
mapped to a repo directory through neighbours identified by exact content
and a file of the same name sits there with the same bytes (flag
TINY-NEIGHBOUR).  A node nobody vouches for stays class 7.

Flags
  UNREADABLE           content (or directory listing) needs root
  DANGLING             symlink whose target does not exist in the tree
  RULE-DPKG-OVERLAP    a rule also matches a dpkg-registered path (should be 0)
  CONFFILE             dpkg lists the path as a conffile
  DPKG-CONFFILE, DPKG-LISTED  factory/ overlay of a path dpkg lists as well
  PRISTINE             md5 equals what the package recorded for this path
  MODIFIED             the package recorded another md5 for this path
  NO-MD5-ENTRY         package lists the path but records no md5 (conffile)
  MATCHES-PACKAGE-FILE md5 equals some file a package ships elsewhere
  SAME / DRIFT         factory/ overlay: equal to the tracked blob / not equal
  EOL-FOLDED           equality holds only after folding CRLF to LF
  SAME-AS-SKELETON, DIFFERS-FROM-SKELETON, SAME-AS-SKEL, DIFFERS-FROM-SKEL

TSV columns
  path type class subclass flag size mode uid gid mtime nlink target sha256
  source recipe generator note former
  type: f regular, l symlink, c/b/p/s special, D directory that could not be
  listed (root-only).  Escapes inside a field: a backslash is doubled, tab
  and newline are written as backslash + t / n.
"""
import argparse
import collections
import datetime
import hashlib
import os
import re
import stat
import subprocess
import sys
import tempfile

CLASSES = collections.OrderedDict([
    (1, "kernel-frozen"),
    (2, "distro-base"),
    (3, "third-party"),
    (4, "first-party"),
    (5, "build-generated"),
    (6, "suspected-residue"),
    (7, "unknown"),
])

# Third-party trees the first inventory round already knew.
PRIOR_THIRD_PARTY = ("/usr/local/lib/ollama/", "/usr/local/lib/aik-ime/",
                     "/usr/share/rime-data/")
PRIOR_THIRD_PARTY_FILES = ("/usr/local/bin/ollama", "/usr/bin/ollama")
MIN_EVIDENCE_BYTES = 16      # below this, equal bytes prove nothing
LF_LIMIT = 8 << 20           # files up to this size also get an EOL-folded hash

# ---------------------------------------------------------------------------
# Rule table.  Row = matcher, class, subclass, who generates the node, the
# in-tree recipe as file:line ("-" when there is none), the evidence note.
# Order matters: first match wins.
# ---------------------------------------------------------------------------
RULES = []


def _add(match, cls, sub, generator, recipe, note, types=None):
    RULES.append(dict(match=match, cls=cls, sub=sub, generator=generator,
                      recipe=recipe, note=note, types=types))


def E(path, cls, sub, generator="", recipe="-", note=""):
    """exact path"""
    _add(("exact", path), cls, sub, generator, recipe, note)


def U(prefix, cls, sub, generator="", recipe="-", note="", types=None):
    """the prefix and everything below it"""
    _add(("under", prefix), cls, sub, generator, recipe, note, types)


def X(pattern, cls, sub, generator="", recipe="-", note="", types=None):
    """regular expression on the path"""
    _add(("rx", re.compile(pattern)), cls, sub, generator, recipe, note, types)


def L(target, cls, sub, generator="", recipe="-", note="", path=None):
    """symlink whose target matches (and whose path matches when given)"""
    _add(("link", re.compile(target),
          re.compile(path) if path else None), cls, sub, generator, recipe,
         note, ("l",))


DEB = "dpkg-deb -x of the distro package"
FB_RECIPE = "w6i-tools/build-iso.sh:47-49 (changelog only)"

# --- 3. prebuilt third party ------------------------------------------------
X(r"^/usr/lib/python3[.][0-9]+/", 3, "python-runtime",
  "copied from the build host; the only in-tree copy commands belong to a "
  "perf harness",
  "AIKernel/test/perf/k9_perf.py:53 (overlay injection, not a factory recipe)",
  "not registered in the tree's dpkg database; *.pyc are bytecode caches")
X(r"^/usr/bin/python3([.][0-9]+)?$", 3, "python-runtime",
  "copied from the build host",
  "AIKernel/test/perf/k9_perf.py:51-52 (overlay injection, not a factory recipe)",
  "interpreter and its python3 link; not registered in the tree's dpkg database")
E("/usr/local/bin/busybox", 3, "busybox", "prebuilt binary tracked in the repo",
  "-", "tracked as factory/usr/local/bin/busybox; no build recipe")
L(r"^busybox$", 3, "busybox", "applet symlink of busybox", "-",
  "three of the applet links are tracked under factory/",
  path=r"^/usr/local/bin/[^/]+$")
E("/usr/bin/fbterm", 3, "fbterm", DEB, FB_RECIPE)
U("/usr/share/doc/fbterm/", 3, "fbterm", DEB)
E("/usr/share/terminfo/f/fbterm", 3, "fbterm", DEB)
E("/usr/share/fonts/truetype/wqy/wqy-microhei.ttc", 3, "fonts-wqy-microhei",
  DEB, FB_RECIPE)
U("/usr/share/doc/fonts-wqy-microhei/", 3, "fonts-wqy-microhei", DEB)
E("/etc/fonts/conf.avail/65-wqy-microhei.conf", 3, "fonts-wqy-microhei", DEB)
E("/etc/fonts/conf.d/65-wqy-microhei.conf", 3, "fonts-wqy-microhei", DEB)
for _name, _lib in (("libfontconfig1", "libfontconfig"), ("libfreetype6", "libfreetype"),
                    ("libpng16-16", "libpng16"), ("libx86-1", "libx86")):
    X(r"^/usr/lib/x86_64-linux-gnu/" + _lib + r"[.]so[.]", 3, _name,
      DEB + " (fbterm dependency)", FB_RECIPE)
    U("/usr/share/doc/%s/" % _name, 3, _name, DEB)
E("/usr/share/doc-base/libpng16-16.libpng16", 3, "libpng16-16", DEB)
X(r"^/usr/bin/qemu-(aarch64|arm)-static$", 3, "qemu-user-static",
  "copied from the build host; no hash lock",
  "build/w17e_factory_refresh.py:70-79",
  "compat L3 emulators; their presence is asserted by packaging/iso/build.sh:55")
E("/usr/sbin/smartctl", 3, "smartmontools",
  "distro package binary, not registered", "-",
  "no copyright file ships for it")
E("/usr/share/smartmontools/drivedb.h", 3, "smartmontools",
  "distro package file, not registered")
E("/usr/local/share/aikernel/fonts/NotoSansMonoCJKsc-Regular.otf", 3,
  "noto-sans-mono-cjk-sc", "copied in; no in-tree installer", "-",
  "referenced by factory/etc/fonts/fonts.conf; name table: Version 2.004, "
  "license fields name the SIL Open Font License 1.1; the license file "
  "ships next to it at /usr/local/share/aikernel/fonts/LICENSE")
E("/usr/share/fonts/opentype/noto/NotoSansCJK-Regular.ttc", 3,
  "noto-sans-cjk-sc", "tracked in the repo", "-",
  "seat interface face (desktop-seat names face 2 = Noto Sans CJK SC); "
  "Ubuntu 22.04 package fonts-noto-cjk 1:20220127+repack1-1; name table: "
  "Version 2.004, license fields name the SIL Open Font License 1.1 and "
  "the license file ships at /usr/share/doc/fonts-noto-cjk/LICENSE")
E("/usr/share/doc/fonts-noto-cjk/LICENSE", 3, "noto-sans-cjk-sc",
  "tracked in the repo", "-",
  "copyright notice (name-table line) + upstream LICENSE verbatim; "
  "upstream commit 523d033d6cb47f4a80c58a35753646f5c3608a78")
E("/usr/local/share/aikernel/fonts/LICENSE", 3, "noto-sans-mono-cjk-sc",
  "tracked in the repo", "-",
  "same license file shipped next to the mono face; upstream commit "
  "523d033d6cb47f4a80c58a35753646f5c3608a78")
E("/usr/local/bin/ollama", 3, "ollama", "copied from the build host",
  "agent/ai/build-rootfs.sh:303 (copies the host binary; no lock)")
U("/usr/local/lib/ollama/", 3, "ollama", "copied from the build host")
U("/usr/local/lib/aik-ime/", 3, "aik-ime-runtime-libs",
  "copies of build-host system libraries, tracked under factory/",
  "build/p55_factory_stage.sh:38-43")
U("/usr/share/rime-data/", 3, "rime-data",
  "copied from an out-of-repo directory, tracked under factory/",
  "build/p55_factory_stage.sh:46-48")

# --- 1. frozen kernel -------------------------------------------------------
X(r"^/usr/lib/modules/[^/]+/", 1, "kernel-module-tree",
  "kernel build tree outside the repo, then depmod",
  "packaging/factory/refresh.py:241-278 (softdog.ko only)",
  "the other .ko files have neither a recipe nor a hash lock in the repo")

# --- 6. suspected residue: every rule states its evidence -------------------
E("/etc/profile.d/auto-fbterm.sh.superseded17", 6, "retired-script",
  "renamed by the base recipe", "agent/ai/build-rootfs.sh:164-169",
  "evidence: the recipe itself retires the script and leaves the renamed file")
E("/etc/resolv.conf", 6, "build-host-dns", "copied from the build host",
  "agent/ai/build-rootfs.sh:46 (copy) and :84 (the recipe's own final content)",
  "evidence: header says systemd-resolved manages the file")
E("/home/aiuser/.aikernel/history", 6, "session-history",
  "shell history written while the image was exercised", "-",
  "evidence: command history of build-time use; same class as the "
  "root/.aikernel/history that ENG-01 removed")
E("/var/lib/ollama/.ollama/id_ed25519", 6, "runtime-identity-key",
  "generated by ollama on first start", "-",
  "evidence: a key file of the ollama account left from a first start")
E("/var/lib/ollama/.ollama/id_ed25519.pub", 6, "runtime-identity-key",
  "generated by ollama on first start", "-",
  "evidence: public half of the same key")

# --- 5. build generated -----------------------------------------------------
X(r"^/dev/[^/]+$", 5, "device-node", "debootstrap mknod", "-",
  "static /dev nodes of the base image", ("c", "b", "p", "s"))
E("/etc/machine-id", 5, "machine-identity", "systemd",
  "w6i-tools/build-iso.sh:119", "shipped empty on purpose")
E("/var/lib/dbus/machine-id", 5, "machine-identity", "dbus",
  "w6i-tools/build-iso.sh:120", "shipped empty on purpose")
E("/var/lib/systemd/random-seed", 5, "machine-identity", "systemd", "-",
  "runtime seed left by a boot of the image")
E("/var/lib/systemd/catalog/database", 5, "systemd-runtime", "systemd", "-",
  "runtime state left by a boot of the image")
U("/var/lib/systemd/timers/", 5, "systemd-runtime", "systemd timers", "-",
  "runtime state left by boots of the image")
E("/var/cache/private", 5, "systemd-private-dir", "systemd", "-",
  "root-only directory; its content was not listed")
E("/var/lib/private", 5, "systemd-private-dir", "systemd", "-",
  "root-only directory; its content was not listed")
E("/var/lib/aikdesktop", 5, "runtime-state-dir", "desktopd", "-",
  "state directory created by build/w76b_install_desktop.py:172-175; "
  "root-only, its content was not listed")
E("/var/log/aik-console", 5, "log-dir", "aik-console", "-",
  "log directory created by packaging/factory/refresh.py:157; root-only, "
  "its content was not listed")
E("/lost+found", 5, "fsck-dir", "mke2fs", "-",
  "root-only directory; its content was not listed")
E("/var/cache/apt/pkgcache.bin", 5, "apt-state", "apt", "-", "binary package cache")
E("/var/cache/apt/srcpkgcache.bin", 5, "apt-state", "apt", "-",
  "binary source index cache")
E("/var/cache/apt/archives/lock", 5, "apt-state", "apt", "-", "lock file")
E("/var/cache/apt/archives/partial", 5, "apt-state", "apt", "-",
  "root-only directory; its content was not listed")
E("/var/lib/apt/lists/lock", 5, "apt-state", "apt", "-", "lock file")
E("/var/lib/apt/lists/partial", 5, "apt-state", "apt", "-",
  "root-only directory; its content was not listed")
E("/var/lib/apt/extended_states", 5, "apt-state", "apt", "-",
  "apt's record of automatically installed packages")
E("/var/lib/apt/daily_lock", 5, "apt-state", "apt cron job", "-",
  "left by a cron run inside the image")
X(r"^/var/lib/apt/lists/[^/]+$", 5, "apt-state", "apt-get update", "-",
  "downloaded package indexes")
U("/var/backups/", 5, "dpkg-apt-backup", "apt and dpkg backup jobs", "-",
  "backups written while the image was running")
X(r"^/var/cache/debconf/.*-old$", 5, "tool-backup", "debconf", "-",
  "automatic previous copy of the debconf database")
X(r"^/var/lib/ucf/(hashfile|registry)[.][0-9]+$", 5, "tool-backup", "ucf", "-",
  "rotated copies of the ucf state files")
E("/var/lib/ollama/.ollama/cache/model-recommendations.json", 5,
  "ollama-runtime", "generated by ollama on first start", "-",
  "root-only cache file; its content was not read")

# --- 4. first party ---------------------------------------------------------
E("/etc/aikernel/FACTORY-MANIFEST.txt", 4, "refresh-metadata",
  "packaging/factory/factory_manifest.py --write", "packaging/factory/refresh.py:493-496")
E("/etc/aikernel/ISO-SNAPSHOT-W82.txt", 4, "refresh-metadata",
  "packaging/factory/refresh.py", "packaging/factory/refresh.py:469-491")
E("/etc/aikernel/ISO-SNAPSHOT-K17.txt", 4, "refresh-metadata",
  "packaging/factory/refresh.py (append-only ledger)",
  "packaging/factory/refresh.py:500")
E("/opt/aikdesktop/desktopd", 4, "desktopd",
  "built in the repo, installed with the desktop bundle",
  "agent/ai/desktop/Makefile:59-60; build/w76b_install_desktop.py:163",
  "not in the factory manifest and not built by make world")
E("/etc/environment", 4, "config-no-source", "base file plus project lines",
  "-", "carries the AIKERNEL_* environment lines; no in-tree source")
E("/etc/sysctl.d/99-aikernel.conf", 4, "config-no-source", "written by hand",
  "-", "no in-tree source")
E("/etc/modules-load.d/aik-softdog.conf", 4, "config-no-source",
  "written by the kernel watchdog step", "-",
  "asserted by packaging/factory/refresh.py:271-277; no in-tree writer")
X(r"^/etc/ai/[^/]+[.]bin$", 4, "model-blob", "written by hand or by a test",
  "-", "AIKWMDL1 container for the kernel's default model directory; "
       "no in-tree generator")
E("/usr/local/share/doc/aik-tls-gateway/README.md", 4, "doc-no-source",
  "written by hand", "-",
  "the unit file points at this path; the content matches no tracked file")
E("/opt/sme/data/sme.config.json", 4, "sme-config",
  "copied from an out-of-repo directory",
  "agent/ai/build-rootfs.sh:219-223", "root-only file; its content was not read")
E("/etc/hostname", 4, "base-recipe-output", "agent/ai/build-rootfs.sh",
  "agent/ai/build-rootfs.sh:88")
E("/etc/hosts", 4, "base-recipe-output", "agent/ai/build-rootfs.sh",
  "agent/ai/build-rootfs.sh:89-93")
E("/etc/fstab", 4, "base-recipe-output", "agent/ai/build-rootfs.sh",
  "agent/ai/build-rootfs.sh:96",
  "the tree carries an extra swapfile line that the recipe does not write")
E("/etc/systemd/system/getty@tty1.service.d/autologin.conf", 4,
  "base-recipe-output", "agent/ai/build-rootfs.sh",
  "agent/ai/build-rootfs.sh:101-105")
E("/etc/systemd/system/serial-getty@ttyS0.service.d/autologin.conf", 4,
  "base-recipe-output", "agent/ai/build-rootfs.sh",
  "agent/ai/build-rootfs.sh:106-110")
E("/home/aiuser/.aikernel/provider.toml", 4, "user-config",
  "provider template written for the demo account",
  "agent/ai/build-rootfs.sh:360-374 (the template; written for root there)")
E("/home/aiuser/.profile", 4, "user-dotfile",
  "written for the demo account", "-",
  "differs from the distro skeleton /etc/skel/.profile")
E("/home/aiuser/.bashrc", 4, "user-dotfile",
  "written for the demo account", "-",
  "differs from the distro skeleton /etc/skel/.bashrc")
L(r".", 4, "systemd-enabled", "systemctl enable", "-",
  "enable link of an AIKernel unit; the unit file is tracked under factory/",
  path=r"^/etc/systemd/system/[^/]+[.]wants/(aik|aikernel|autocondense|ollama)")
E("/root", 7, "unknown", "-", "-",
  "root-only home directory; its content was not listed. "
  "agent/ai/build-rootfs.sh:72-74 and packaging/factory/refresh.py:190-212 "
  "write into it")

# --- 2. distro base, generated by maintainer scripts ------------------------
E("/etc/ld.so.cache", 2, "ldconfig", "ldconfig",
  "packaging/factory/refresh.py:233 (regenerated at every refresh)",
  "also written by the libc-bin maintainer script")
E("/var/cache/ldconfig", 2, "ldconfig", "ldconfig", "-",
  "root-only auxiliary cache directory; its content was not listed")
U("/etc/ssl/certs/", 2, "update-ca-certificates", "update-ca-certificates",
  "-", "run by the ca-certificates maintainer script")
E("/etc/ssl/private", 2, "update-ca-certificates", "ca-certificates", "-",
  "root-only directory; its content was not listed")
U("/etc/alternatives/", 2, "update-alternatives", "update-alternatives", "-",
  "run from package maintainer scripts", ("l",))
L(r"^/etc/alternatives/", 2, "update-alternatives", "update-alternatives", "-",
  "link of the alternatives system")
X(r"^/etc/rc[0-6S][.]d/", 2, "update-rc.d", "update-rc.d", "-",
  "run from package maintainer scripts")
U("/var/lib/systemd/deb-systemd-helper-enabled/", 2, "deb-systemd-helper",
  "deb-systemd-helper", "-", "run from package maintainer scripts")
X(r"^/var/cache/debconf/", 2, "debconf", "debconf", "-",
  "written whenever a package configures")
U("/var/lib/ucf/", 2, "ucf", "ucf", "-", "written by packages that use ucf")
X(r"^/etc/pam[.]d/common-", 2, "pam-auth-update", "pam-auth-update", "-",
  "templates live under /usr/share/pam")
U("/var/lib/pam/", 2, "pam-auth-update", "pam-auth-update", "-",
  "state written by pam-auth-update")
E("/usr/lib/udev/hwdb.bin", 2, "systemd-hwdb", "systemd-hwdb update", "-",
  "run by the udev maintainer script")
E("/usr/share/info/dir", 2, "install-info", "install-info", "-",
  "run by the base-files maintainer script")
for _path, _script, _skeleton in (
        ("/etc/nsswitch.conf", "libc-bin", "/usr/share/libc-bin/nsswitch.conf"),
        ("/etc/networks", "base-files", "/usr/share/base-files/networks"),
        ("/etc/profile", "base-files", "/usr/share/base-files/profile"),
        ("/etc/adduser.conf", "adduser", "/usr/share/adduser/adduser.conf")):
    E(_path, 2, "postinst-skeleton", _script + " maintainer script", "-",
      "compared at run time with the package skeleton " + _skeleton)
E("/etc/ca-certificates.conf", 2, "update-ca-certificates",
  "ca-certificates maintainer script (debconf)", "-",
  "selection list of trusted certificates")
E("/etc/hosts.allow", 2, "postinst-template", "libwrap0 maintainer script", "-",
  "the script writes the commented template inline")
E("/etc/hosts.deny", 2, "postinst-template", "libwrap0 maintainer script", "-",
  "the script writes the commented template inline")
X(r"^/etc/(passwd|passwd-|group|group-|shadow|shadow-|gshadow|gshadow-|"
  r"[.]pwd[.]lock|security/opasswd|subuid|subgid|subuid-|subgid-|shells)$",
  2, "account-db", "passwd tools and package maintainer scripts", "-",
  "base account database; also carries the accounts AIKernel adds "
  "(aiuser, ollama, aikdesk, group aik-gate)")
E("/var/lib/shells.state", 2, "update-shells", "update-shells", "-",
  "state of the login shell list")
E("/etc/apt/sources.list", 2, "apt-sources", "debootstrap / apt setup", "-",
  "names the package mirror of the base image")
E("/home/aiuser/.bash_logout", 2, "useradd-skel", "useradd copying /etc/skel",
  "-", "skeleton file of the demo account; compared with /etc/skel at run time")
L(r".", 2, "systemd-enabled", "systemctl enable", "-",
  "enable link of a distro unit; some point at units that are not installed",
  path=r"^/etc/systemd/system/[^/]+[.]wants/")
X(r"^/etc/systemd/system/[^/]+$", 2, "systemd-alias", "systemctl enable", "-",
  "alias link of a distro unit", ("l",))
X(r"^/dev/(fd|stdin|stdout|stderr)$", 2, "fd-links", "debootstrap", "-",
  "standard file descriptor links under /dev")
E("/etc/localtime", 2, "base-link", "-", "-",
  "zoneinfo link; its creator cannot be identified from inside the tree")
E("/etc/mtab", 2, "base-link", "-", "-", "mount table link")
X(r"^/lib(32|x32)$", 2, "merged-usr-link", "debootstrap", "-",
  "merged-usr alias link")
X(r"^/etc/dpkg/", 2, "dpkg-config", "dpkg", "-", "dpkg configuration links",
  ("l",))
E("/usr/local/man", 2, "base-link", "debootstrap", "-", "hierarchy link")
E("/var/spool/mail", 2, "base-link", "debootstrap", "-", "hierarchy link")

# Version strings read from binaries and modules at run time.
PROBES = (
    ("/usr/bin/python3.10", rb"3[.][0-9]+[.][0-9]+"),
    ("/usr/local/bin/busybox", rb"BusyBox v[ -~]{0,60}"),
    ("/usr/bin/fbterm", rb"FbTerm version [0-9.]+"),
    ("/usr/bin/qemu-aarch64-static", rb"qemu-aarch64 version [ -~]{0,60}"),
    ("/usr/bin/qemu-arm-static", rb"qemu-arm version [ -~]{0,60}"),
    ("/usr/sbin/smartctl", rb"7[.][0-9] 20[0-9]{2}-[0-9]{2}-[0-9]{2} r[0-9]+"),
)
VERMAGIC = re.compile(rb"vermagic=[ -~]{1,80}")


def rule_hit(node):
    """First rule that matches the node, or None."""
    path = node["path"]
    for rule in RULES:
        kind, arg = rule["match"][0], rule["match"][1]
        if rule["types"] and node["type"] not in rule["types"]:
            continue
        if kind == "exact":
            ok = path == arg
        elif kind == "under":
            ok = path == arg or path.startswith(arg)
        elif kind == "rx":
            ok = bool(arg.match(path))
        else:
            ok = (bool(arg.match(node["target"]))
                  and (rule["match"][2] is None
                       or bool(rule["match"][2].match(path))))
        if ok:
            return rule
    return None


# ---------------------------------------------------------------------------
# helpers
# ---------------------------------------------------------------------------
def esc(text):
    return str(text).replace("\\", "\\\\").replace("\t", "\\t").replace("\n", "\\n")


def stamp(seconds):
    return datetime.datetime.fromtimestamp(
        int(seconds), datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%S")


def read_text(path):
    with open(path, "rb") as fh:
        return fh.read().decode("utf-8", "surrogateescape")


def exists_in_tree(root, path, depth=0):
    """realpath-style existence check that never leaves the tree."""
    if depth > 40:
        return False
    parts = [p for p in path.split("/") if p not in ("", ".")]
    cur = ""
    for i, part in enumerate(parts):
        if part == "..":
            cur = cur.rsplit("/", 1)[0]
            continue
        cur = cur + "/" + part
        try:
            mode = os.lstat(root + cur).st_mode
        except OSError:
            return False
        if stat.S_ISLNK(mode):
            try:
                target = os.readlink(root + cur)
            except OSError:
                return False
            if not target.startswith("/"):
                target = cur.rsplit("/", 1)[0] + "/" + target
            joined = [p for p in target.split("/") if p] + parts[i + 1:]
            return exists_in_tree(root, "/" + "/".join(joined), depth + 1)
    return True


class Walker:
    """Lists every node under root.  Only regular files are ever opened."""

    def __init__(self, root):
        self.root = root.rstrip("/")
        self.nodes = []
        self.read_errors = 0
        self.list_errors = 0

    def walk(self):
        self._rec("")
        self.nodes.sort(key=lambda n: n["path"])
        return self.nodes

    def _node(self, path, st, kind):
        return dict(path=path, type=kind, size=st.st_size,
                    mode="%04o" % (st.st_mode & 0o7777), uid=st.st_uid,
                    gid=st.st_gid, mtime=stamp(st.st_mtime),
                    nlink=st.st_nlink, target="", sha256="", sha256_lf="",
                    md5="", base=[], flags=[])

    def _rec(self, rel):
        ap = self.root + rel
        try:
            names = sorted(os.listdir(ap))
        except OSError:
            self.list_errors += 1
            self.read_errors += 1
            node = dict(path=rel or "/", type="D", size=0, mode="", uid=-1,
                        gid=-1, mtime="", nlink=0, target="", sha256="",
                        sha256_lf="", md5="", base=["UNREADABLE"], flags=[])
            try:
                node.update(self._node(rel or "/", os.lstat(ap), "D"),
                            base=["UNREADABLE"], flags=[])
            except OSError:
                pass
            self.nodes.append(node)
            return
        for name in names:
            path = (rel + "/" + name) if rel else "/" + name
            full = ap + "/" + name
            try:
                st = os.lstat(full)
            except OSError:
                self.read_errors += 1
                continue
            mode = st.st_mode
            if stat.S_ISDIR(mode):
                self._rec(path)
            elif stat.S_ISREG(mode):
                node = self._node(path, st, "f")
                self._digest(full, node)
                self.nodes.append(node)
            elif stat.S_ISLNK(mode):
                node = self._node(path, st, "l")
                try:
                    node["target"] = os.readlink(full)
                except OSError as exc:
                    node["target"] = "<error %d>" % exc.errno
                    node["base"].append("UNREADABLE")
                self.nodes.append(node)
            else:
                kind = ("c" if stat.S_ISCHR(mode) else
                        "b" if stat.S_ISBLK(mode) else
                        "p" if stat.S_ISFIFO(mode) else
                        "s" if stat.S_ISSOCK(mode) else "?")
                self.nodes.append(self._node(path, st, kind))

    def _digest(self, full, node):
        try:
            fd = os.open(full, os.O_RDONLY | os.O_NOFOLLOW | os.O_NONBLOCK)
        except OSError:
            self.read_errors += 1
            node["base"].append("UNREADABLE")
            return
        try:
            if not stat.S_ISREG(os.fstat(fd).st_mode):
                node["base"].append("UNREADABLE")
                return
            with os.fdopen(fd, "rb") as fh:
                fd = -1
                data = fh.read()
        except OSError:
            self.read_errors += 1
            node["base"].append("UNREADABLE")
            return
        finally:
            if fd >= 0:
                os.close(fd)
        node["sha256"] = hashlib.sha256(data).hexdigest()
        node["md5"] = hashlib.md5(data).hexdigest()
        if len(data) <= LF_LIMIT:
            node["sha256_lf"] = hashlib.sha256(
                data.replace(b"\r\n", b"\n")).hexdigest()


class Dpkg:
    """What the dpkg database of the tree registers and checksums."""

    def __init__(self, root):
        self.merged = {}
        for alias in ("/bin", "/sbin", "/lib", "/lib64", "/lib32"):
            link = root + alias
            if os.path.islink(link):
                target = os.path.normpath("/" + os.readlink(link))
                if target == "/usr" + alias:
                    self.merged[alias] = target
        self.registered = {}      # canonical path -> package names
        self.conffiles = {}       # canonical path -> package names
        self.expected = {}        # canonical path -> {md5: package names}
        self.by_digest = {}       # md5 -> "package:path" strings
        self.package_names = set()
        info = os.path.join(root, "var/lib/dpkg/info")
        if not os.path.isdir(info):
            return
        for name in sorted(os.listdir(info)):
            package = name.rpartition(".")[0].split(":")[0]
            full = os.path.join(info, name)
            try:
                if name.endswith(".list") or name.endswith(".conffiles"):
                    self.package_names.add(package)
                    table = self.conffiles if name.endswith(".conffiles") else None
                    for line in read_text(full).split("\n"):
                        if line.startswith("/"):
                            key = self.canon(os.path.normpath(line))
                            self.registered.setdefault(key, set()).add(package)
                            if table is not None:
                                table.setdefault(key, set()).add(package)
                elif name.endswith(".md5sums"):
                    self.package_names.add(package)
                    with open(full, "rb") as fh:
                        for raw in fh.read().split(b"\n"):
                            if len(raw) < 34:
                                continue
                            digest = raw[:32].decode("ascii", "replace")
                            # .md5sums paths have no leading slash
                            key = self.canon(os.path.normpath(
                                "/" + raw[34:].decode("utf-8", "surrogateescape")))
                            self.expected.setdefault(key, {}).setdefault(
                                digest, set()).add(package)
                            self.by_digest.setdefault(digest, []).append(
                                "%s:%s" % (package, key))
            except OSError:
                continue

    def canon(self, path):
        prefix = "/" + path.split("/", 2)[1]
        if prefix in self.merged:
            return self.merged[prefix] + path[len(prefix):]
        return path

    def recorded_digests(self, path):
        """md5 values the packages recorded for exactly this path."""
        return self.expected.get(path, {})

    def copies(self, digest):
        """'package:path' strings whose recorded md5 is `digest`."""
        return self.by_digest.get(digest, [])


class Repo:
    """Tracked content of the repository, for identity and overlay checks."""

    def __init__(self, repo, manifest_paths=None):
        self.by_sha = {}          # blob sha256 -> repo paths
        self.by_lf = {}           # EOL-folded blob sha256 -> repo paths
        self.overlay = {}         # tree path -> repo path under factory/
        self.blob = {}            # repo path -> sha256 (regular files only)
        self.link = {}            # repo path -> link target (symlinks only)
        self.git_ok = False
        self.manifest = set(manifest_paths or ())
        self._load_git(repo)
        if manifest_paths is None:
            self._load_manifest(repo)

    def _load_git(self, repo):
        def git(*args):
            return subprocess.run(["git", "-C", repo] + list(args),
                                  capture_output=True)
        listing = git("ls-files", "-s", "-z")
        if listing.returncode != 0:
            return
        entries = []
        for item in listing.stdout.split(b"\0"):
            if not item:
                continue
            meta, _, path = item.partition(b"\t")
            mode, blob, _stage = meta.split()
            if mode == b"160000":          # submodule: not our content
                continue
            entries.append((path.decode("utf-8", "surrogateescape"),
                            blob.decode(), mode == b"120000"))
        proc = subprocess.Popen(["git", "-C", repo, "cat-file", "--batch"],
                                stdin=subprocess.PIPE, stdout=subprocess.PIPE)
        for path, blob, is_link in sorted(entries):
            try:
                proc.stdin.write((blob + "\n").encode())
                proc.stdin.flush()
                header = proc.stdout.readline().split()
                size = int(header[2])
                data = proc.stdout.read(size)
                proc.stdout.read(1)
            except (OSError, ValueError, IndexError):
                break
            if is_link:
                # The blob of a symlink is its target text: not file content.
                self.link[path] = data.decode("utf-8", "surrogateescape")
            else:
                sha = hashlib.sha256(data).hexdigest()
                self.by_sha.setdefault(sha, []).append(path)
                self.blob[path] = sha
                if len(data) <= LF_LIMIT:
                    folded = hashlib.sha256(data.replace(b"\r\n", b"\n")).hexdigest()
                    if folded != sha:
                        self.by_lf.setdefault(folded, []).append(path)
            if path.startswith("factory/"):
                self.overlay["/" + path[len("factory/"):]] = path
        else:
            self.git_ok = True
        proc.stdin.close()
        proc.wait()

    def _load_manifest(self, repo):
        previous = sys.dont_write_bytecode
        sys.dont_write_bytecode = True
        folder = os.path.join(repo, "packaging", "factory")
        try:
            sys.path.insert(0, folder)
            try:
                module = __import__("factory_manifest")
            finally:
                sys.path.remove(folder)
                sys.modules.pop("factory_manifest", None)
            self.manifest = {e["path"] for e in module.ENTRIES}
        except Exception:
            self.manifest = set()
        finally:
            sys.dont_write_bytecode = previous


# ---------------------------------------------------------------------------
# attribution
# ---------------------------------------------------------------------------
class Inventory:
    def __init__(self, root, repo, nodes=None):
        self.root = root.rstrip("/")
        self.repo = repo
        self.nodes = nodes if nodes is not None else Walker(self.root).walk()
        self.dpkg = Dpkg(self.root)
        self.by_path = {n["path"]: n for n in self.nodes}
        self._bytes = {}

    def bytes_of(self, path):
        if path not in self._bytes:
            try:
                with open(self.root + path, "rb") as fh:
                    self._bytes[path] = fh.read()
            except OSError:
                self._bytes[path] = b""
        return self._bytes[path]

    def rows(self):
        rows = [self.classify(node) for node in self.nodes]
        self._rescue_tiny(rows)
        for row in rows:
            row["former"] = self.formerly_unattributed(row)
        return rows

    def formerly_unattributed(self, row):
        """True for the nodes the first inventory round counted as unattributed."""
        node = row["node"]
        path = node["path"]
        if node["type"] == "D":
            return False
        if path in self.repo.manifest or path in self.repo.overlay:
            return False
        if (path.startswith("/var/lib/dpkg/")
                or self.dpkg.registered.get(self.dpkg.canon(path))):
            return False
        return not (path in PRIOR_THIRD_PARTY_FILES
                    or path.startswith(PRIOR_THIRD_PARTY))

    def _rescue_tiny(self, rows):
        """A file below MIN_EVIDENCE_BYTES cannot prove its origin by content
        alone (plenty of tracked files are only a few bytes long).  It is
        accepted as repo content when the tree directory it lives in already
        maps to a repo directory through neighbours identified by exact
        content, and a file of the same name sits there with the same bytes."""
        proven = {}
        for row in rows:
            if (row["sub"] == "repo-content"
                    and "EOL-FOLDED" not in row["node"]["flags"]):
                proven.setdefault(os.path.dirname(row["node"]["path"]), set()).add(
                    os.path.dirname(row["source"].split(",")[0]))
        for row in rows:
            node = row["node"]
            if (row["cls"] != 7 or node["type"] != "f" or not node["sha256"]
                    or "UNREADABLE" in node["flags"]):
                continue
            folder = os.path.dirname(node["path"])
            for repo_dir in sorted(proven.get(folder, ())):
                candidate = repo_dir + "/" + os.path.basename(node["path"])
                folded = candidate in self.repo.by_lf.get(node["sha256"], [])
                if (self.repo.blob.get(candidate) in (node["sha256"], node["sha256_lf"])
                        or folded):
                    row.update(cls=4, sub="repo-content", source=candidate,
                               generator="tracked in the repo beside identified neighbours",
                               note="too small to identify by content alone; "
                                    "byte-identical to " + candidate)
                    node["flags"].append("TINY-NEIGHBOUR")
                    if folded:
                        node["flags"].append("EOL-FOLDED")
                    break

    def classify(self, node):
        path, kind = node["path"], node["type"]
        flags = node["flags"] = list(node["base"])
        out = dict(node=node, cls=7, sub="unknown", source="",
                   generator="", recipe="-", note="")
        if kind == "l" and not exists_in_tree(self.root, path):
            flags.append("DANGLING")
        if path.startswith("/var/lib/dpkg/"):
            out.update(cls=2, sub="dpkg-metadata", generator="dpkg database",
                       note="package database of the tree")
            return out
        packages = (self.dpkg.registered.get(self.dpkg.canon(path))
                    if kind != "D" else None)
        rule = rule_hit(node)
        if rule:
            out.update(cls=rule["cls"], sub=rule["sub"],
                       generator=rule["generator"], recipe=rule["recipe"],
                       note=rule["note"])
            if packages:
                flags.append("RULE-DPKG-OVERLAP")
            self._rule_evidence(node, rule, flags, out)
            return out
        if kind == "D":
            out["note"] = "root-only directory; its content was not listed"
            return out
        if path in self.repo.manifest:
            out.update(cls=4, sub="manifest",
                       generator="packaging/factory/factory_manifest.py", source=path,
                       note="installed and audited by the manifest module")
            return out
        overlay = self.repo.overlay.get(path)
        if overlay:
            # A file the project tracks under factory/ is the project's copy,
            # even when dpkg lists the path too (an overlaid distro conffile).
            out.update(cls=4, sub="repo-overlay", generator="factory/ overlay",
                       source=overlay, note="tracked under factory/")
            if packages:
                flags.append("DPKG-CONFFILE" if self.dpkg.conffiles.get(
                    self.dpkg.canon(path)) else "DPKG-LISTED")
            if kind == "f":
                if "UNREADABLE" in flags:
                    pass
                elif self._same_as_blob(node, overlay):
                    flags.append("SAME")
                else:
                    flags.append("DRIFT")
            elif kind == "l":
                flags.append("SAME" if node["target"] == self.repo.link.get(overlay)
                             else "DRIFT")
            return out
        if packages:
            out.update(cls=2, sub="dpkg-registered",
                       source=",".join(sorted(packages)),
                       generator="dpkg package")
            if self.dpkg.conffiles.get(self.dpkg.canon(path)):
                flags.append("CONFFILE")
            if kind == "f" and node["md5"]:
                recorded = self.dpkg.recorded_digests(self.dpkg.canon(path))
                if node["md5"] in recorded:
                    flags.append("PRISTINE")
                else:
                    flags.append("MODIFIED" if recorded else "NO-MD5-ENTRY")
            return out
        if kind == "f" and node["size"] >= MIN_EVIDENCE_BYTES:
            hit = self.repo.by_sha.get(node["sha256"])
            if hit:
                out.update(cls=4, sub="repo-content",
                           source=",".join(hit[:3]),
                           generator="tracked in the repo at another path",
                           note="byte-identical to " + (hit[0] if len(hit) == 1
                                                        else "%d tracked paths" % len(hit)))
                return out
            hit = self.repo.by_sha.get(node["sha256_lf"])
            if hit:
                out.update(cls=4, sub="repo-content", source=",".join(hit[:3]),
                           generator="tracked in the repo at another path",
                           note="identical to " + hit[0] + " after folding CRLF to LF")
                flags.append("EOL-FOLDED")
                return out
            copies = self.dpkg.copies(node["md5"])
            if copies:
                out.update(cls=2, sub="dpkg-content-copy",
                           source=",".join(copies[:2]),
                           generator="dpkg package file at another path",
                           note="byte-identical to " + copies[0])
                return out
        if kind == "l":
            out["note"] = "symlink not covered by any rule"
        elif kind == "f":
            out["note"] = "not covered by any rule and identical to nothing tracked"
        return out

    def _same_as_blob(self, node, overlay):
        want = self.repo.blob.get(overlay)
        return bool(want) and (want == node["sha256"]
                               or want == node["sha256_lf"]
                               or overlay in self.repo.by_lf.get(node["sha256"], []))

    def _rule_evidence(self, node, rule, flags, out):
        sub, path = rule["sub"], node["path"]
        if sub == "runtime-identity-key":
            # The evidence about the generator is read from the ollama binary,
            # never from the key files themselves.
            binary = self.by_path.get("/usr/local/bin/ollama")
            has = bool(binary and b"id_ed25519" in self.bytes_of("/usr/local/bin/ollama"))
            out["note"] += ("; the ollama binary carries the id_ed25519 "
                            "generator string: %s" % ("yes" if has else "no"))
        if node["type"] != "f" or "UNREADABLE" in flags:
            return
        if node["size"] >= MIN_EVIDENCE_BYTES:
            copies = self.dpkg.copies(node["md5"])
            if copies:
                flags.append("MATCHES-PACKAGE-FILE")
                out["note"] += "; byte-identical to " + copies[0]
        data = self.bytes_of(path)
        if sub == "kernel-module-tree" and path.endswith(".ko"):
            found = VERMAGIC.search(data)
            if found:
                out["note"] += "; " + found.group(0).decode("ascii", "replace")
        for probe, pattern in PROBES:
            if path == probe:
                found = re.search(pattern, data)
                if found:
                    out["note"] += "; binary string: " + found.group(0).decode("ascii", "replace")
        if sub == "useradd-skel":
            skel = self.by_path.get("/etc/skel/" + os.path.basename(path))
            same = bool(skel and skel["sha256"] and skel["sha256"] == node["sha256"])
            flags.append("SAME-AS-SKEL" if same else "DIFFERS-FROM-SKEL")
        if sub == "build-host-dns":
            out["note"] += (
                "; header present: %s; package systemd-resolved registered: %s"
                % ("yes" if b"systemd-resolved" in data else "no",
                   "yes" if "systemd-resolved" in self.dpkg.package_names else "no"))
        if sub == "retired-script":
            out["note"] += "; live /etc/profile.d/auto-fbterm.sh present: %s" % (
                "yes" if "/etc/profile.d/auto-fbterm.sh" in self.by_path else "no")
        if sub == "postinst-skeleton":
            skeleton = self.by_path.get(rule["note"].rsplit(" ", 1)[-1])
            same = bool(skeleton and skeleton["sha256"]
                        and skeleton["sha256"] == node["sha256"])
            flags.append("SAME-AS-SKELETON" if same else "DIFFERS-FROM-SKELETON")


TSV_HEAD = ("path\ttype\tclass\tsubclass\tflag\tsize\tmode\tuid\tgid\tmtime\t"
            "nlink\ttarget\tsha256\tsource\trecipe\tgenerator\tnote\tformer")


def tsv_line(row):
    node = row["node"]
    return "\t".join([
        esc(node["path"]), node["type"], str(row["cls"]), row["sub"],
        ",".join(sorted(node["flags"])), str(node["size"]), node["mode"],
        str(node["uid"]), str(node["gid"]), node["mtime"], str(node["nlink"]),
        esc(node["target"]), node["sha256"], esc(row["source"]),
        esc(row["recipe"]), esc(row["generator"]), esc(row["note"]),
        "1" if row["former"] else "0"])


def tsv_text(rows):
    return TSV_HEAD + "\n" + "".join(tsv_line(r) + "\n" for r in rows)


def summarize(rows):
    def slot():
        return [0, 0, 0, 0, 0]      # files, bytes, links, special, unreadable dirs

    def bump(acc, node):
        kind = node["type"]
        if kind == "f":
            acc[0] += 1
            acc[1] += node["size"]
        elif kind == "l":
            acc[2] += 1
        elif kind == "D":
            acc[4] += 1
        else:
            acc[3] += 1

    by_class = collections.OrderedDict((c, slot()) for c in CLASSES)
    by_sub = collections.OrderedDict()
    former = collections.OrderedDict((c, slot()) for c in CLASSES)
    flags = collections.Counter()
    total = slot()
    for row in rows:
        cls = row["cls"]
        bump(by_class[cls], row["node"])
        bump(total, row["node"])
        key = (cls, row["sub"])
        by_sub.setdefault(key, slot())
        bump(by_sub[key], row["node"])
        if row["former"]:
            bump(former[cls], row["node"])
        for flag in row["node"]["flags"]:
            flags[flag] += 1
    return dict(by_class=by_class, by_sub=by_sub, former=former, flags=flags,
                total=total)


def summary_text(inv, summary):
    lines = []

    def emit(line=""):
        lines.append(line)

    def table(title, mapping, total):
        emit(title)
        emit("class  name              files      bytes  links  special  root-only-dirs")
        for cls in list(CLASSES) + [0]:
            f, b, l, s, d = mapping[cls] if cls else total
            emit("%-6s %-16s %7d %10d %6d %8d %14d" % (
                cls or "total", CLASSES.get(cls, ""), f, b, l, s, d))
        emit()

    total = summary["total"]
    emit("== ENG-05 factory tree inventory ==")
    emit("nodes: regular=%d links=%d special=%d root-only-dirs=%d" % (
        total[0], total[2], total[3], total[4]))
    emit("regular logical bytes: %d" % total[1])
    emit("dpkg: packages=%d registered_paths=%d" % (
        len(inv.dpkg.package_names), len(inv.dpkg.registered)))
    emit("repo: manifest_entries=%d factory_overlays=%d tracked_blobs=%d" % (
        len(inv.repo.manifest), len(inv.repo.overlay), len(inv.repo.blob)))
    emit("manifest module loaded=%s git index read=%s" % (
        "yes" if inv.repo.manifest else "no", "yes" if inv.repo.git_ok else "no"))
    emit()
    table("== by class ==", summary["by_class"], total)
    emit("== by subclass (largest first) ==")
    for key in sorted(summary["by_sub"], key=lambda k: (-summary["by_sub"][k][1], k)):
        f, b, l, s, d = summary["by_sub"][key]
        emit("%d %-26s files=%5d bytes=%10d links=%4d special=%d root-only-dirs=%d"
             % (key[0], key[1], f, b, l, s, d))
    emit()
    table("== formerly-unattributed nodes by class ==", summary["former"],
          [sum(v[i] for v in summary["former"].values()) for i in range(5)])
    emit("== flags ==")
    emit(" ".join("%s=%d" % kv for kv in sorted(summary["flags"].items())) or "(none)")
    return "\n".join(lines) + "\n"


# ---------------------------------------------------------------------------
# selftest
# ---------------------------------------------------------------------------
def selftest():
    tmp = tempfile.mkdtemp(prefix="eng05-selftest-")
    root = os.path.join(tmp, "root")
    repo = os.path.join(tmp, "repo")
    ok = True

    def check(label, cond, extra=""):
        nonlocal ok
        print("%-5s %s%s" % ("PASS" if cond else "FAIL", label,
                             (" | " + extra) if extra else ""))
        if not cond:
            ok = False

    def put(base, rel, data, mode=0o644):
        full = os.path.join(base, rel)
        os.makedirs(os.path.dirname(full), exist_ok=True)
        with open(full, "wb") as fh:
            fh.write(data)
        os.chmod(full, mode)

    def link(rel, target):
        full = os.path.join(root, rel)
        os.makedirs(os.path.dirname(full), exist_ok=True)
        os.symlink(target, full)

    try:
        foo = b"#!/bin/sh\necho package foo payload\n" * 2
        put(root, "var/lib/dpkg/info/foo.list",
            b"/usr/bin/foo\n/etc/foo.conf\n/usr/bin/baz\n/etc/alternatives/README\n"
            b"/etc/systemd/journald.conf\n")
        put(root, "var/lib/dpkg/info/foo.md5sums",
            ("%s  usr/bin/foo\n%s  usr/bin/baz\n" % (
                hashlib.md5(foo).hexdigest(),
                hashlib.md5(b"original baz payload\n" * 2).hexdigest())).encode())
        put(root, "var/lib/dpkg/info/libc-bin.md5sums",
            ("%s  usr/share/libc-bin/nsswitch.conf\n"
             % hashlib.md5(b"hosts: files dns\n" * 2).hexdigest()).encode())
        put(root, "var/lib/dpkg/info/foo.conffiles",
            b"/etc/foo.conf\n/etc/systemd/journald.conf\n")
        put(root, "var/lib/dpkg/status", b"Package: foo\nStatus: install ok installed\n")
        put(root, "usr/bin/foo", foo, 0o755)                      # 2 PRISTINE
        put(root, "etc/foo.conf", b"# edited conffile\n")          # 2 NO-MD5-ENTRY
        put(root, "etc/systemd/journald.conf", b"[Journal]\nSystemMaxUse=8M\n" * 2)
        put(root, "usr/bin/baz", b"tampered payload\n" * 2, 0o755)  # 2 MODIFIED
        put(root, "usr/lib/foo-copy", foo)                        # 2 content copy
        put(root, "etc/skel/.bash_logout", b"# skel logout line\n" * 2)
        put(root, "home/aiuser/.bash_logout", b"# skel logout line\n" * 2)   # 2 SAME-AS-SKEL
        put(root, "home/aiuser/.bashrc", b"# project bashrc\n" * 2)          # 4
        put(root, "usr/lib/modules/6.18.39/modules.dep", b"kernel/x.ko:\n")
        put(root, "usr/lib/modules/6.18.39/kernel/x.ko",
            b"\x7fELFvermagic=6.18.39 SMP preempt mod_unload \x00" * 2)
        put(root, "usr/bin/python3.10", b"3.10.12 [GCC 11.4.0]\n" * 2, 0o755)
        put(root, "usr/lib/python3.10/os.py", b"# stdlib\n" * 4)
        put(root, "usr/lib/python3.10/__pycache__/os.cpython-310.pyc", b"o\r\r\n" * 4)
        link("usr/bin/python3", "python3.10")
        put(root, "usr/local/bin/busybox", b"BusyBox v1.30.1 (Ubuntu)\n" * 2, 0o755)
        link("usr/local/bin/ls", "busybox")
        put(root, "usr/bin/qemu-arm-static", b"ELF qemu-arm version 6.2.0\n" * 2, 0o755)
        put(root, "usr/local/lib/aik-ime/libx.so.1.2.3", b"\x7fELFlib" * 4)
        put(root, "etc/ld.so.cache", b"ld.so.cache payload\n" * 2)
        put(root, "etc/ssl/certs/ca-certificates.crt", b"cert bundle\n" * 4)
        link("etc/ssl/certs/abc.pem", "abc.pem.0")
        link("etc/alternatives/editor", "/usr/bin/vim")
        link("usr/bin/editor", "/etc/alternatives/editor")
        put(root, "etc/alternatives/README", b"alternatives readme\n" * 2)
        link("etc/rc2.d/S01foo", "../init.d/foo")
        put(root, "var/cache/debconf/config.dat", b"debconf database\n" * 2)
        put(root, "var/cache/debconf/config.dat-old", b"debconf database\n" * 2)
        put(root, "var/cache/debconf/passwords.dat", b"")
        put(root, "var/lib/ucf/hashfile", b"hashfile\n" * 4)
        put(root, "var/lib/ucf/hashfile.3", b"hashfile\n" * 4)
        put(root, "etc/pam.d/common-auth", b"pam config\n" * 2)
        put(root, "etc/nsswitch.conf", b"hosts: files dns\n" * 2)
        put(root, "usr/share/libc-bin/nsswitch.conf", b"hosts: files dns\n" * 2)
        put(root, "etc/passwd", b"root:x:0:0:root:/root:/bin/bash\n")
        put(root, "etc/machine-id", b"")
        put(root, "var/lib/systemd/timers/stamp-fstrim.timer", b"")
        put(root, "var/backups/dpkg.status.0", b"old status\n" * 2)
        put(root, "etc/resolv.conf",
            b"# managed by man:systemd-resolved(8)\nnameserver 127.0.0.53\n" * 2)
        put(root, "home/aiuser/.aikernel/history", b"ask hi\nexit\n" * 2)
        put(root, "etc/ai/model.bin", b"AIKWMDL1\x02payload\n" * 2)
        put(root, "etc/aikernel/ISO-SNAPSHOT-W82.txt", b"version=test\n" * 2)
        put(root, "opt/aikdesktop/desktopd", b"\x7fELFdesktopd\n" * 2, 0o755)
        put(root, "opt/aikdesktop/static/app.js", b"console.log('desktop')\n" * 2)
        put(root, "opt/aikdesktop/data/apps.json", b'{"apps": ["one", "two"]}\n' * 2)
        put(root, "opt/aikdesktop/data/pin.json", b"{}\n")      # tiny, neighbour vouches
        put(root, "opt/mystery/blob", b"nobody knows where this came from\n" * 2)
        put(root, "opt/mystery/pin.json", b"{}\n")              # tiny, nobody vouches
        put(root, "usr/local/bin/ollama", b"\x7fELFollama id_ed25519 generator\n" * 2, 0o755)
        put(root, "var/lib/ollama/.ollama/id_ed25519.pub", b"ssh-ed25519 AAAAFAKEKEY\n" * 3)
        link("etc/systemd/system/sshd.service", "/lib/systemd/system/ssh.service")
        put(root, "etc/motd", b"welcome to version 9\n" * 2)
        put(root, "etc/aikernel/policy.conf", b"[user:demo]\n" * 4)
        put(root, "usr/local/bin/occ", b"\x7fELFocc binary\n" * 4, 0o755)
        link("etc/systemd/system/multi-user.target.wants/ollama.service",
             "../ollama.service")
        link("etc/systemd/system/multi-user.target.wants/ssh.service",
             "/lib/systemd/system/ssh.service")

        os.makedirs(os.path.join(repo, "build"))
        put(repo, "factory/etc/motd", b"welcome to version 8\n" * 2)
        put(repo, "factory/etc/systemd/journald.conf", b"[Journal]\nSystemMaxUse=8M\n" * 2)
        put(repo, "factory/etc/aikernel/policy.conf", b"[user:demo]\n" * 4)
        put(repo, "desktop/static/app.js", b"console.log('desktop')\n" * 2)
        put(repo, "desktop/data/apps.json", b'{"apps": ["one", "two"]}\n' * 2)
        put(repo, "desktop/data/pin.json", b"{}\n")
        put(repo, "factory/usr/local/bin/busybox", b"BusyBox v1.30.1 (Ubuntu)\n" * 2)
        # tracked symlinks under factory/: an applet link and two plain overlay links
        for rel, target in (("usr/local/bin/ls", "busybox"),
                            ("opt/demo/run", "../usr/local/bin/occ"),
                            ("opt/demo/old", "../usr/local/bin/occ")):
            os.makedirs(os.path.dirname(os.path.join(repo, "factory", rel)), exist_ok=True)
            os.symlink(target, os.path.join(repo, "factory", rel))
        link("opt/demo/run", "../usr/local/bin/occ")
        link("opt/demo/old", "../usr/local/bin/gone")
        put(repo, "packaging/factory/factory_manifest.py", b"ENTRIES = [{'path': '/usr/local/bin/occ'}]\n")
        env = dict(os.environ, GIT_AUTHOR_NAME="t", GIT_AUTHOR_EMAIL="t@example.invalid",
                   GIT_COMMITTER_NAME="t", GIT_COMMITTER_EMAIL="t@example.invalid")
        for args in (["init", "-q"], ["add", "."], ["commit", "-q", "-m", "fixture"]):
            subprocess.run(["git", "-C", repo] + args, check=True, env=env,
                           capture_output=True)

        def snapshot(base):
            seen = []
            for folder, dirs, files in os.walk(base):
                for name in sorted(dirs) + sorted(files):
                    full = os.path.join(folder, name)
                    st = os.lstat(full)
                    seen.append((os.path.relpath(full, base), st.st_mode,
                                 st.st_size, st.st_mtime_ns))
            return sorted(seen)

        before = (snapshot(root), snapshot(repo))
        repo_index = Repo(repo)
        first = Inventory(root, repo_index)
        second = Inventory(root, Repo(repo))
        text_a = tsv_text(first.rows())
        text_b = tsv_text(second.rows())
        check("output is stable across two runs", text_a == text_b)
        check("nothing was written into the tree or the repo",
              before == (snapshot(root), snapshot(repo)))
        check("no __pycache__ left in the repo",
              not os.path.exists(os.path.join(repo, "build", "__pycache__")))
        check("manifest module was imported", "/usr/local/bin/occ" in repo_index.manifest,
              "entries=%d" % len(repo_index.manifest))

        got = {}
        for row in first.rows():
            got[row["node"]["path"]] = (row["cls"], row["sub"],
                                        set(row["node"]["flags"]))
        want = {
            "/usr/bin/foo": (2, "dpkg-registered", {"PRISTINE"}),
            "/etc/foo.conf": (2, "dpkg-registered", {"NO-MD5-ENTRY", "CONFFILE"}),
            "/etc/systemd/journald.conf": (4, "repo-overlay", {"SAME", "DPKG-CONFFILE"}),
            "/usr/bin/baz": (2, "dpkg-registered", {"MODIFIED"}),
            "/usr/lib/foo-copy": (2, "dpkg-content-copy", set()),
            "/var/lib/dpkg/status": (2, "dpkg-metadata", set()),
            "/home/aiuser/.bash_logout": (2, "useradd-skel", {"SAME-AS-SKEL"}),
            "/home/aiuser/.bashrc": (4, "user-dotfile", set()),
            "/usr/lib/modules/6.18.39/kernel/x.ko": (1, "kernel-module-tree", set()),
            "/usr/lib/modules/6.18.39/modules.dep": (1, "kernel-module-tree", set()),
            "/usr/bin/python3.10": (3, "python-runtime", set()),
            "/usr/bin/python3": (3, "python-runtime", set()),
            "/usr/lib/python3.10/os.py": (3, "python-runtime", set()),
            "/usr/lib/python3.10/__pycache__/os.cpython-310.pyc": (3, "python-runtime", set()),
            "/usr/local/bin/busybox": (3, "busybox", set()),
            "/usr/local/bin/ls": (3, "busybox", set()),
            "/usr/bin/qemu-arm-static": (3, "qemu-user-static", set()),
            "/usr/local/lib/aik-ime/libx.so.1.2.3": (3, "aik-ime-runtime-libs", set()),
            "/etc/ld.so.cache": (2, "ldconfig", set()),
            "/etc/ssl/certs/ca-certificates.crt": (2, "update-ca-certificates", set()),
            "/etc/ssl/certs/abc.pem": (2, "update-ca-certificates", {"DANGLING"}),
            "/etc/alternatives/editor": (2, "update-alternatives", {"DANGLING"}),
            "/usr/bin/editor": (2, "update-alternatives", {"DANGLING"}),
            "/etc/alternatives/README": (2, "dpkg-registered", set()),
            "/etc/rc2.d/S01foo": (2, "update-rc.d", {"DANGLING"}),
            "/var/cache/debconf/config.dat": (2, "debconf", set()),
            "/var/cache/debconf/config.dat-old": (5, "tool-backup", set()),
            "/var/cache/debconf/passwords.dat": (2, "debconf", set()),
            "/var/lib/ucf/hashfile": (2, "ucf", set()),
            "/var/lib/ucf/hashfile.3": (5, "tool-backup", set()),
            "/etc/pam.d/common-auth": (2, "pam-auth-update", set()),
            "/etc/nsswitch.conf": (2, "postinst-skeleton",
                                   {"SAME-AS-SKELETON", "MATCHES-PACKAGE-FILE"}),
            "/etc/passwd": (2, "account-db", set()),
            "/etc/machine-id": (5, "machine-identity", set()),
            "/var/lib/systemd/timers/stamp-fstrim.timer": (5, "systemd-runtime", set()),
            "/var/backups/dpkg.status.0": (5, "dpkg-apt-backup", set()),
            "/etc/resolv.conf": (6, "build-host-dns", set()),
            "/home/aiuser/.aikernel/history": (6, "session-history", set()),
            "/var/lib/ollama/.ollama/id_ed25519.pub": (6, "runtime-identity-key", set()),
            "/usr/local/bin/ollama": (3, "ollama", set()),
            "/etc/ai/model.bin": (4, "model-blob", set()),
            "/etc/aikernel/ISO-SNAPSHOT-W82.txt": (4, "refresh-metadata", set()),
            "/opt/aikdesktop/desktopd": (4, "desktopd", set()),
            "/opt/aikdesktop/static/app.js": (4, "repo-content", set()),
            "/opt/aikdesktop/data/apps.json": (4, "repo-content", set()),
            "/opt/aikdesktop/data/pin.json": (4, "repo-content", {"TINY-NEIGHBOUR"}),
            "/opt/mystery/blob": (7, "unknown", set()),
            "/opt/mystery/pin.json": (7, "unknown", set()),
            "/etc/motd": (4, "repo-overlay", {"DRIFT"}),
            "/etc/aikernel/policy.conf": (4, "repo-overlay", {"SAME"}),
            "/usr/local/bin/occ": (4, "manifest", set()),
            "/etc/systemd/system/multi-user.target.wants/ollama.service":
                (4, "systemd-enabled", {"DANGLING"}),
            "/etc/systemd/system/multi-user.target.wants/ssh.service":
                (2, "systemd-enabled", {"DANGLING"}),
            "/etc/systemd/system/sshd.service": (2, "systemd-alias", {"DANGLING"}),
            "/opt/demo/run": (4, "repo-overlay", {"SAME"}),
            "/opt/demo/old": (4, "repo-overlay", {"DRIFT"}),
        }
        bad = []
        for path in sorted(want):
            have = got.get(path)
            if (have is None or have[:2] != want[path][:2]
                    or not want[path][2] <= have[2]):
                bad.append("%s got=%s want=%s" % (path, have, want[path]))
        check("every fixture node gets its class, subclass and flags",
              not bad, "; ".join(bad[:4]))
        check("no fixture node is left out", set(want) <= set(got),
              "rows=%d" % len(got))

        rows = first.rows()
        summary = summarize(rows)
        regular = [n for n in first.nodes if n["type"] == "f"]
        check("summary file count equals the row count",
              summary["total"][0] == len(regular),
              "files=%d" % summary["total"][0])
        check("summary byte total equals the sum of the rows",
              summary["total"][1] == sum(n["size"] for n in regular))
        by_path = {r["node"]["path"]: r for r in rows}
        excluded = ("/usr/bin/foo", "/etc/foo.conf", "/usr/bin/baz",
                    "/etc/alternatives/README", "/var/lib/dpkg/status", "/etc/motd",
                    "/etc/aikernel/policy.conf", "/usr/local/bin/occ",
                    "/usr/local/bin/busybox", "/usr/local/bin/ls", "/opt/demo/run",
                    "/opt/demo/old", "/etc/systemd/journald.conf")
        included = ("/usr/lib/foo-copy", "/opt/mystery/blob", "/etc/ld.so.cache",
                    "/usr/bin/python3.10", "/usr/bin/python3",
                    "/usr/bin/qemu-arm-static")
        check("formerly-unattributed set leaves out dpkg, manifest and overlay nodes",
              not any(by_path[p]["former"] for p in excluded))
        check("formerly-unattributed set keeps the rest",
              all(by_path[p]["former"] for p in included))
        check("no rule shadows a dpkg-registered path",
              summary["flags"].get("RULE-DPKG-OVERLAP", 0) == 0)
        check("subclass table adds up to the class table",
              all(sum(v[i] for (c, _name), v in summary["by_sub"].items() if c == cls)
                  == summary["by_class"][cls][i]
                  for cls in CLASSES for i in range(5)))
        check("formerly-unattributed counts never exceed the class counts",
              all(summary["former"][cls][i] <= summary["by_class"][cls][i]
                  for cls in CLASSES for i in range(5)))
        notes = {r["node"]["path"]: r["note"] for r in rows}
        check("vermagic is read from the module",
              "vermagic=6.18.39" in notes["/usr/lib/modules/6.18.39/kernel/x.ko"])
        check("version string is read from the interpreter",
              "3.10.12" in notes["/usr/bin/python3.10"])
        check("residue rule states both facts",
              "header present: yes" in notes["/etc/resolv.conf"]
              and "registered: no" in notes["/etc/resolv.conf"], notes["/etc/resolv.conf"])
        check("key rule takes its evidence from the ollama binary",
              "generator string: yes" in notes["/var/lib/ollama/.ollama/id_ed25519.pub"],
              notes["/var/lib/ollama/.ollama/id_ed25519.pub"])
        check("package identity is reported for a generated base file",
              "byte-identical to foo:" not in notes["/etc/nsswitch.conf"]
              and "libc-bin:/usr/share/libc-bin/nsswitch.conf" in notes["/etc/nsswitch.conf"],
              notes["/etc/nsswitch.conf"])
        check("--root without --repo is refused",
              main(["--root", root]) == 2 and main(["--repo", repo]) == 2)
        check("writing inside the tree is refused",
              main(["--root", root, "--repo", repo, "--tsv",
                    os.path.join(root, "x.tsv")]) == 2)
        check("refused runs wrote nothing", not os.path.exists(os.path.join(root, "x.tsv")))
        out_tsv, out_txt = os.path.join(tmp, "out.tsv"), os.path.join(tmp, "out.txt")
        check("a normal run succeeds and writes the two files outside the tree",
              main(["--root", root, "--repo", repo, "--tsv", out_tsv, "--out", out_txt]) == 0
              and os.path.isfile(out_tsv) and os.path.isfile(out_txt))
        with open(out_tsv, "rb") as fh:
            check("the written TSV equals the in-memory text", fh.read() == text_a.encode())
        check("the tree and the repo are still untouched",
              before == (snapshot(root), snapshot(repo)))

        # A directory the running user may not list is reported, not skipped.
        locked = os.path.join(root, "var/log/aik-console")
        put(root, "var/log/aik-console/demo.log", b"log line\n" * 2)
        os.chmod(locked, 0)
        try:
            if os.access(locked, os.R_OK):
                print("SKIP  unreadable directory (this user may list it anyway)")
            else:
                third = Inventory(root, Repo(repo))
                blind = {r["node"]["path"]: r for r in third.rows()}
                check("unreadable directory becomes a visible root-only row",
                      "/var/log/aik-console" in blind
                      and blind["/var/log/aik-console"]["node"]["type"] == "D"
                      and "UNREADABLE" in blind["/var/log/aik-console"]["node"]["flags"]
                      and blind["/var/log/aik-console"]["cls"] == 5
                      and "/var/log/aik-console/demo.log" not in blind,
                      "cls=%s flags=%s" % (
                          blind.get("/var/log/aik-console", {}).get("cls"),
                          blind.get("/var/log/aik-console", {}).get("node", {}).get("flags")))
        finally:
            os.chmod(locked, 0o755)
    finally:
        import shutil
        shutil.rmtree(tmp, ignore_errors=True)
    print("SELFTEST %s" % ("PASS" if ok else "FAIL"))
    return 0 if ok else 1


# ---------------------------------------------------------------------------
# CLI
# ---------------------------------------------------------------------------
def main(argv=None):
    parser = argparse.ArgumentParser(
        description="ENG-05 factory tree component inventory (read-only)")
    parser.add_argument("--root", help="factory tree to inspect")
    parser.add_argument("--repo", help="repository checkout to compare against")
    parser.add_argument("--tsv", help="write one row per path to this file")
    parser.add_argument("--out", help="write the summary to this file "
                                      "(default: stdout)")
    parser.add_argument("--selftest", action="store_true",
                        help="prove attribution, stability and read-only behaviour "
                             "on a throw-away fixture")
    args = parser.parse_args(argv)
    if args.selftest:
        return selftest()
    if not args.root or not args.repo:
        print("--root and --repo are both required", file=sys.stderr)
        return 2
    root = os.path.abspath(args.root)
    repo = os.path.abspath(args.repo)
    if not os.path.isdir(root):
        print("factory tree not found: %s" % root, file=sys.stderr)
        return 2
    for name, target in (("--tsv", args.tsv), ("--out", args.out)):
        if target:
            full = os.path.abspath(target)
            inside = (os.path.commonpath([full, root]) == root
                      or os.path.commonpath([full, repo]) == repo)
            if inside:
                print("%s may not point inside --root or --repo: %s"
                      % (name, target), file=sys.stderr)
                return 2
    inv = Inventory(root, Repo(repo))
    rows = inv.rows()
    summary = summarize(rows)
    text = summary_text(inv, summary)
    if args.tsv:
        with open(args.tsv, "w", encoding="utf-8", errors="surrogateescape",
                  newline="\n") as fh:
            fh.write(tsv_text(rows))
        print("wrote %s (%d rows)" % (args.tsv, len(rows)))
    if args.out:
        with open(args.out, "w", encoding="utf-8", errors="surrogateescape",
                  newline="\n") as fh:
            fh.write(text)
        print("wrote %s" % args.out)
    else:
        sys.stdout.write(text)
    return 0


if __name__ == "__main__":
    sys.exit(main())
