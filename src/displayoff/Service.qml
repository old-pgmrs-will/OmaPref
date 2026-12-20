import QtQuick
import Quickshell
import Quickshell.Io
import Quickshell.Wayland

// Turns the displays off after `seconds` of idle time and back on at the next
// input. It never starts the screensaver. OmaPref writes the seconds to ~/.config/omarchy/omapref/display-off.json,
// outside this folder because the shell reloads every plugin when a plugin file changes.
Item {
  id: root

  property var shell: null

  readonly property string configPath: Quickshell.env("HOME") + "/.config/omarchy/omapref/display-off.json"
  property int seconds: 0
  property bool displaysOff: false

  function readConfig(text) {
    var value = 0
    try {
      value = Math.floor(Number(JSON.parse(text).seconds))
    } catch (error) {
      value = 0
    }
    var next = isFinite(value) && value > 0 && value <= 86400 ? value : 0
    if (next === root.seconds) return
    root.seconds = next
    // A retimed IdleMonitor may keep its old timeout until it is switched off and on again.
    rearmTimer.restart()
    if (next === 0 && root.displaysOff) root.wake()
  }

  function sleepDisplays() {
    if (root.seconds === 0 || offProcess.running) return
    root.displaysOff = true
    // Omarchy's idle service reports `enabled: false` while stay-awake is on or an app inhibits idle.
    offProcess.command = ["bash", "-lc", "[[ $(omarchy-shell idle status 2>/dev/null | jq -r .enabled) == true ]] && omarchy-brightness-display off"]
    offProcess.running = true
  }

  function wake() {
    root.displaysOff = false
    if (onProcess.running) return
    onProcess.running = true
  }

  FileView {
    id: configFile
    path: root.configPath
    watchChanges: true
    printErrors: false
    onLoaded: root.readConfig(text())
    onFileChanged: reload()
    onLoadFailed: root.readConfig("{}")
  }

  IdleMonitor {
    enabled: root.seconds > 0 && !rearmTimer.running
    timeout: Math.max(1, root.seconds)
    respectInhibitors: true
    onIsIdleChanged: {
      if (isIdle) root.sleepDisplays()
      else if (root.displaysOff) root.wake()
    }
  }

  Timer {
    id: rearmTimer
    interval: 150
    repeat: false
  }

  Process {
    id: offProcess
    onExited: function(exitCode) {
      // Nothing was turned off when the status check refused.
      if (exitCode !== 0) root.displaysOff = false
      // The user came back while the displays were going off.
      else if (!root.displaysOff) root.wake()
    }
  }

  Process {
    id: onProcess
    command: ["bash", "-lc", "omarchy-brightness-display on"]
  }
}
