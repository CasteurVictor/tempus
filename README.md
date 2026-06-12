# Tempus

Automatic time tracking for KDE Plasma (Fedora / Plasma 6). Tempus watches
which window is focused and records how you spend your time — no manual
timers. Native Qt6/Kirigami UI, system tray control, idle detection, and
per-app reports.

## How it works

- **Wayland (Plasma 6):** at startup Tempus loads a small KWin script over
  DBus (`kwinscript/tracker.js`). The script runs inside KWin and reports
  active-window and title changes back to Tempus on the session bus. It is
  unloaded when Tempus quits.
- **X11:** falls back to KWindowSystem (`KX11Extras`).
- **Idle:** KIdleTime closes the current interval retroactively once you have
  been idle past the threshold (Settings, default 3 minutes), and resumes on
  activity.
- **Storage:** SQLite at `~/.local/share/tempus/tempus.db`. One row per
  (app, window title) focus interval; a 30-second heartbeat keeps the open
  interval fresh so a crash loses almost nothing.

## Build dependencies (Fedora)

```sh
sudo dnf install cmake ninja-build gcc-c++ extra-cmake-modules \
    qt6-qtbase-devel qt6-qtdeclarative-devel \
    kf6-kconfig-devel kf6-kwindowsystem-devel kf6-kidletime-devel \
    kf6-kstatusnotifieritem-devel kf6-kquickcharts
```

(`kf6-kirigami` and `kf6-qqc2-desktop-style` are runtime requirements that
ship with Plasma.)

## Build & run

```sh
cmake -B build -G Ninja
cmake --build build
./build/bin/tempus
```

## Install

```sh
sudo cmake --install build
```

This installs the `tempus` binary and the desktop entry, so the app shows up
in the launcher.

## Privacy

All data stays on your machine, in the SQLite file above. Delete the file to
erase history.
