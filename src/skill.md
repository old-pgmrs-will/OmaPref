---
name: omapref
description: >
  Change Omarchy 4.5/4.6 desktop settings with the omapref command: theme, bar,
  dock, fonts, defaults, language, power, and the other phase-1 settings.
  Use when a desktop setting should change without hand-editing config.
  omapref set idle is the only shell.json write.
---

# OmaPref

`omapref` changes Omarchy 4.5/4.6 settings through `omarchy` commands. Leave `/usr/share/omarchy/` untouched. After every write, trust the value a new `omapref status` reads back.

## Commands

```
omapref status --json
omapref set <id> <value> --json
omapref set idle <screensaver-seconds> <lock-seconds> --json
omapref open
omapref skill install
omapref --version
```

`status` and `set` exit 0 on success and 1 on failure. Errors go to stderr. `--json` on `set` includes `ok`, `error`, `notice`, and the value read back. `omapref` with no arguments opens the window, same as `omapref open`.

## Ids

`theme`, `background.next`, `font`, `cjk`, `textSize`, `barPosition`, `barBackground`, `barVisible`, `clockFormat`, `clockVertical`, `batteryPercent`, `gaps`, `corners`, `transparency`, `singleRatio`, `animations`, `layout`, `dockPosition`, `dockAutohide`, `dock.pin`, `dock.unpin`, `scale`, `nightlight`, `stayAwake`, `screensaver`, `pointerSpeed`, `terminal`, `browser`, `editor`, `agent`, `dictation`, `language`, `dns`, `dns.custom`, `power`, `bluetooth`, `touchpad`, `touchscreen`, `notifications`, `crashCapture`, `suspendMenu`, `autoSleep`, `hibernation`, `displayOff`, `fullscreen`, `setup.keyboard`, `setup.input`.

Switches take `on` or `off`. Closed sets:

- `cjk`: `default`, `jp`, `kr`, `sc`, `tc`, `hk`
- `textSize`: integers 9–20
- `barPosition`, `dockPosition`: `top`, `bottom`, `left`, `right`
- `barBackground`: `opaque`, `glassy`, `none`
- `corners`: `theme`, `sharp`, `rounded`
- `transparency`: `opaque`, `transparent`, `glassy`
- `layout`: `dwindle`, `scrolling`, `floating`
- `scale`: 0.5–4 (`1`, `1.25`, `1.6`, `2`, `3`, `4`, or another number in range)
- `pointerSpeed`: `-1` to `1` (menu steps of `0.25`; lower is slower)
- `power`: `power-saver`, `balanced`, `performance`
- `dns`: `Cloudflare`, `Google`, `DHCP`
- `clockFormat`: a menu format, or any other printable format of at most 80 characters
- `clockVertical`: a short format of at most 80 characters; newlines are allowed
- `dock.pin` and `dock.unpin`: a desktop id matching `^[A-Za-z0-9._+-]{1,200}$`

`background.next`, `dns.custom`, `setup.keyboard`, and `setup.input` take the value `open`.

## Writes that are not a plain command

- `omapref set agent <name>` writes `~/.config/omarchy/defaults/agent` and does not launch the agent. Allowed names: `pi`, `omp`, `opencode`, `ori`, `claude`, `codex`, `grok`, `openclaw`, `agy`, `hermes`, `copilot`, `crush`, `cursor-agent`, `muse`, `kimi`, `qwen`, `dsh`, `mcode`, `kiro-cli`, `freebuff`, `kilo`, `devin`, `amp`, `commandcode`.
- `omapref set dictation <backend>` opens that backend's installer in a terminal. Do not write the dictation file. Backends: `superwhisper`, `voxtype`.
- `autoSleep` and `hibernation` open a terminal that runs `sudo`. `off` writes `/etc/systemd/logind.conf.d/90-ai-server.conf` or `/etc/systemd/sleep.conf.d/90-ai-server.conf`, and `on` removes it. logind is reloaded, never restarted. The value read back changes only after the terminal finishes, so run `omapref status` again then.
- DNS, keyboard setup, and input-method setup open a terminal. They can ask for an administrator password. OmaPref does not collect passwords.
- `omapref set idle` changes only `idle.screensaver` and `idle.lock` in `~/.config/omarchy/shell.json`, keeps every other key, and reloads the shell. The screensaver is a whole number of seconds greater than zero. The lock is 0 (no lock, screensaver only) or whole seconds at least the screensaver time. Stay awake stops the screensaver too, so use lock 0 to keep only the screensaver.
- `omapref set displayOff <seconds>` turns only the displays off after that many idle seconds (0 = off, up to 86400), with no screensaver and no lock. It installs and enables the user plugin `omapref.display-off` in `~/.config/omarchy/plugins/` and writes the seconds to `~/.config/omarchy/omapref/display-off.json`. Stay awake and app idle inhibitors stop it too. For a screen-off-only setup, also run `omapref set screensaver off` and keep the lock at 0.
- `omapref set pointerSpeed` changes only an active `sensitivity` line in `~/.config/hypr/input.lua`, never `kb_layout`, and applies it with `hyprctl keyword input:sensitivity`.

## Refusals

Outside Omarchy 4.5/4.6, the pages stay read-only. A value outside the list is refused. Night light, notification silencing, crash capture, and the suspend menu compare the current state and toggle once. If that current value is unknown, run `omapref status` and set again.

Phase 1 does not write monitor arrangement, keyboard repeat, numeric window metrics, a night-light schedule, or bar widget order.
