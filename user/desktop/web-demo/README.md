# AIKernel desktop demo (W76b factory/VM bundle, B5/W2 席位接线)

This directory is installed as `/opt/aikdesktop`. Since B5/W2 the desktop is a
**per-seat user process**, not a system service: `aik-console` starts
`desktopd` as the logged-in seat user, and the AI backend is the **same `occ`**
that the console uses. It is still not a real OS window manager (W84).

## AI surface

`/api/chat` no longer talks to a model endpoint. For each message desktopd
spawns, as the seat user:

```text
occ --desktop-chat $HOME/.occ/sessions.db ses_<32hex> <dev>:<ino>
```

writes the user message (≤4096 bytes) to its stdin, closes the write side,
and concatenates the `T`/`R` frames from stdout
(`user/shared/include/desktop/occ_chat.h`). The first message of a desktop chat
creates the OCC session with

```text
occ --desktop-session-new $HOME/.occ/sessions.db     # stdout: sid<TAB>dev:ino
```

and stores the id as `occ_sid` in `$AIK_DESKTOP_ROOT/chats/<sid>.json`
(`{"occ_sid": "ses_…", "messages": […]}`; legacy files stay plain arrays).
Model config, key, trace and audit are OCC's: the same
`$HOME/.aikernel/model.toml`, `$HOME/.occ/`, `$HOME/.aikernel/audit.log` as the
console. desktopd holds **no** key and opens **no** outbound connection.

Exit codes from `occ --desktop-chat` are reported as-is, never masked by the
demo reply: `0` ok, `3` unconfigured (`503`), `4` busy (`409`), `130`
interrupted, `1` error, `2` protocol/argument (`502`); a timeout
(`AIK_DESKTOP_CHAT_TIMEOUT`, default 120 s) is `504`. The JSON shape of
`/api/chat` is unchanged (`reply`/`actions`/`source`/`took_ms`/`session`,
errors as `{"error": …}`); `source` is now `"occ"` instead of
`"forwarder"`/`"direct"`/`"demo"`. `?fallback=` still returns the built-in
demo responder on request.

## Seat mode vs. static shell

`AIK_DESKTOP_SEAT`:

- `vga` / `serial` — **seat mode**. Requires a non-empty, writable `HOME`;
  `AIK_DESKTOP_ROOT` defaults to `$HOME/.aikernel/desktop` (0700, created on
  start) and the process redirects its own stdout/stderr to
  `$AIK_DESKTOP_ROOT/desktopd.log` (0600).
- unset / `none` — **static shell** (the system `aik-desktop.service` case).
  UI and static assets work, `/api/chat` always answers
  `503 {"error": "no seat session"}`, no OCC is spawned and no model config
  is read.

Port: `127.0.0.1:8091` by default, loopback only; the reserved ports
8000/8080/8761/9443/9999/11434 are refused. The first seat that logs in owns
the port; a second seat fails to bind and says so in its log.

## Browser identity (zero UI change)

At startup desktopd generates 32 random bytes (`/dev/urandom`) as a 64-hex
token and writes:

- `$AIK_DESKTOP_ROOT/token` (0600) — the token;
- `$AIK_DESKTOP_ROOT/url` (0600) — `http://127.0.0.1:<port>/?token=<hex>`.

Opening the `url` file's address returns
`Set-Cookie: aik_seat=<hex>; HttpOnly; SameSite=Strict; Path=/` and a 302 to
the same path without the query. Afterwards `/api/*` accepts the cookie or
`Authorization: Bearer <hex>`. `/api/theme` and static assets are exempt (the
first screen loads without credentials). `Host` must be
`127.0.0.1:<port>` / `localhost:<port>` / `[::1]:<port>`, and a present
`Origin` must be the same HTTP origin — otherwise 403. A missing or wrong
token is 401 plain text pointing at the `url` file. This protects against
other local uids and cross-site/rebinding requests; it does not defend
against root.

## Layout

- `static/**`, `locales/**`, `theme.json` — read-only payload.
- `data/apps-catalog.json` — virtual app catalog used only when the host has
  fewer than 5 real `.desktop` entries. Catalog apps create virtual windows;
  no host process is started.
- `data/{notifs,desktop,pin}.json` — first-start seed templates.

## Runtime state

`AIK_DESKTOP_ROOT` (seat mode: `$HOME/.aikernel/desktop`; system service:
`/var/lib/aikdesktop`) holds `theme.json`, `desktop.json`, `notifs.json`,
`pin.json`, `chats/`, `screenshots/`, runtime-generated icons, `token`,
`url` and (seat mode) `desktopd.log`. State files are written atomically with
mode **0600**.

## Environment

| Variable | Default | Meaning |
|---|---|---|
| `AIK_DESKTOP_SEAT` | unset | `vga`/`serial` = seat process; unset/`none` = static shell |
| `AIK_DESKTOP_ROOT` | `$HOME/.aikernel/desktop` (seat), `/var/lib/aikdesktop` (unit) | writable state root |
| `AIK_DESKTOP_PORT` | `8091` | loopback HTTP port; 8000/8080/8761/9443/9999/11434 are refused |
| `AIK_DESKTOP_BIND` | `127.0.0.1` | loopback only (`127.0.0.1`, `localhost`, `::1`) |
| `AIK_DESKTOP_OCC` | `/usr/local/bin/occ` | OCC binary used for `--desktop-chat` / `--desktop-session-new` |
| `AIK_DESKTOP_CHAT_TIMEOUT` | `120` | seconds before the OCC child is SIGTERM/SIGKILLed |
| `AIK_DESKTOP_VM` | `0` | `1` re-enables the L1-only SSH tunnel to the VM API host; factory/VM must keep `0` |
| `AIK_DESKTOP_SCREENSHOT` | `0` | `auto` probes Playwright; factory keeps `0` → `/api/screenshot` 503 |
| `AIK_DESKTOP_APPS_DIR` | `/usr/share/applications` | real `.desktop` scan; <5 visible apps triggers the bundled virtual catalog |

The OCC child gets `OCC_READ_TOOLS=1 OCC_RECALL_TOOL=1 OCC_NETCFG_TOOLS=1`
plus the inherited environment, with `OCC_ORCH_TOOLS` removed and **no**
`--allow-w2` (write tools stay fail-closed).

## Health / invocation

```sh
cat "$AIK_DESKTOP_ROOT/url"             # 带 ?token= 的入口地址
curl -s -H "Cookie: aik_seat=$(cat "$AIK_DESKTOP_ROOT/token")" \
     http://127.0.0.1:8091/api/health
```

On the VM `desktop.screenshot` is unavailable (no Playwright/chromium):
`/api/screenshot` returns HTTP 503 `screenshot unavailable`, and
`/api/health` reports `desktop.screenshot = "unavailable"`. The W76 L1
demo's 12/12 screenshot evidence remains the screenshot evidence; VM
screenshots are W84/optional.

## Tests

`tests/desktop/web-demo/` (plain `python3`, no root/QEMU/network, isolated
`HOME` and temp state roots, stub `occ`):

```sh
make -C user/desktop/web-demo all
python3 tests/desktop/web-demo/test_occ_contract.py    # OCC argv/env/frames/exit codes
python3 tests/desktop/web-demo/test_auth.py            # Host / Origin / token / cookie
python3 tests/desktop/web-demo/test_static_shell.py    # AIK_DESKTOP_SEAT=none → 503, no spawn
python3 tests/desktop/web-demo/test_no_direct_model.py # no endpoint, model.toml not read
```

## Uninstall

```sh
systemctl disable --now aik-desktop.service
rm -f /etc/systemd/system/aik-desktop.service
systemctl daemon-reload
rm -rf /opt/aikdesktop /var/lib/aikdesktop
```

`ai`, `aikernel-api`, OCC sessions and SME do not depend on this service:
stopping/disabling it only makes `desktop_*` tools return
`E_DESKTOP_UNAVAILABLE`; console sessions and `$HOME/.occ` stay intact.
