# iOS4aTV

Run stock **iOS 6.1.3 (iPad UI)** alongside **Apple TV Software 5.3** on a jailbroken **Apple TV 2nd Generation (`AppleTV2,1` / `K66AP`, build `10B809`)** — with **instant live switching** (no reboot, no boot-chain modifications) and a cold-boot safety guard that always boots cleanly into stock Apple TV on power cycle.

---

## Features

- **Instant Live Dual-Boot Switching (No Reboot)**
  - **Apple TV → iOS 6:** Click the **bright0nTV** tile right on the Apple TV 5.3 main menu (`iOS6.appliance` + `BRApplianceManager` whitelist bypass).
  - **iOS 6 → Apple TV:** Tap the **bright0nTV** app (`SwitchToTV.app`) on the iOS 6 Home Screen.
  - **Brick-Proof Cold-Boot Guard:** A startup guard in `/usr/libexec/cydia/startup` restores `/Applications` and `/System/Library/Fonts` on every power cycle, so unplugging the Apple TV always boots cleanly into stock Apple TV 5.3.
- **Full Stock iPad iOS 6.1.3 UI & Apps**
  - Uses a private iPad2,1 6.1.3 (`10B329`) `dyld_shared_cache_armv7` injected per-app via `backboardd` without polluting system daemons or `sshd`.
  - Working **Settings** preference bundles (`AirPortSettings`, `BluetoothSettings`, `AccessibilitySettings`, `Wallpaper`, etc.) via `dlopen_preflight`/`dlopen` canonical-path fallback for stashed `/var/ios6/root_stash/SystemLibrary/PreferenceBundles/` bundles.
  - Fixed **widescreen `1280×720` silver iPad title bars** (`UINavigationBar` fallback when bar width exceeds iPad's 1024px).
  - Native **Cydia 1.1.30** & **Melder** support on the iOS 6 Home Screen.
  - Optional per-app or global 4:3 (`1024×768 → 960×720`) compatibility mode via `/var/mobile/Library/Preferences/com.ios4atv.prefs.plist`.
- **Bluetooth Mouse, Keyboard, & Controls**
  - **Bluetooth Mouse Support:** `BTMouseEnabler.dylib` unlocks HID Pointing/Combo devices in `BTServer`, shows mice in Apple TV's Bluetooth Settings with automatic PIN `0000` pairing, and bridges reports (including Apple Magic Mouse 1) to `MouseSupport` + `libhidsupport` (`hidspringboard.dylib`).
  - **Keyboard Home and Lock buttons:** On a Bluetooth or USB keyboard, **Esc** is the iOS **Home** button (single press = Home, double press = Multitasking switcher, hold = long-press) and **Eject** is the **Lock** button.
  - **Apple Remote (experimental):** The arrows move the mouse pointer (faster while held), the center button taps or unlocks, **Menu** is the **Home** button, and **Play/Pause** is the **Lock** button. Push the pointer against an edge of the screen to scroll that way.
  - **Magic Mouse 1 scrolling (experimental):** Slide a finger on the mouse to scroll whatever is under the pointer. If turning it on ever crashes Bluetooth, it stays off until `/tmp/com.ios4atv.magicmouse.trying` is deleted.
  - **Swipe or tap to unlock:** Choose in **Settings > bright0nTV**. Swipe is the default.
  - **Switching Screen:** Shows the bright0nTV logo while switching between Apple TV and iOS 6, instead of a plain black screen. The TV itself can still go black for a moment when the resolution changes.
  - **HDMI Never-Blank & Picture Frame:** Keeps HDMI on. When iOS 6 goes idle, it shows the Lock Screen and then the Picture Frame slideshow (if there are photos) instead of a black screen. Locking it yourself stays on the Lock Screen.

---

## Requirements

1. **Apple TV 2nd Generation (`AppleTV2,1`)** on **Apple TV Software 5.3 (iOS 6.1.4, build `10B809`)**, jailbroken (e.g., Seas0nPass) with:
   - **OpenSSH** (`root` password `alpine` by default, or an SSH key)
   - **Cydia Substrate** (`mobilesubstrate`)
   - **Link Identity Editor** (`ldid`)
   - **MouseSupport** (`jp.ashikase.mousesupport`, which pulls in `libhidsupport`)
   - *(The installer automatically checks for and installs missing Cydia packages via `apt-get`.)*
2. **Mac** with **Xcode Command Line Tools** (`clang`, `hdiutil`, `unzip`, `tar`, `ssh`, `scp`).
3. **Donor IPSW:** `iPad2,1_6.1.3_10B329_Restore.ipsw` (iPad 2 Wi-Fi, iOS 6.1.3, build `10B329`) placed in the root of this repository (or passed via `--ipsw`).
4. **Free Space on Apple TV `/private/var`:** At least ~1.2 GB free on the data partition (`/private/var`).

---

## Quick Install

1. Place `iPad2,1_6.1.3_10B329_Restore.ipsw` in the repository root directory.
2. Make sure your Apple TV 2 is powered on and connected to the same local network (Ethernet recommended for fastest transfer and recovery).
3. Run the one-command installer:

```bash
./install.sh Apple-TV.local
```

Or specify the Apple TV's IP address directly (and optionally `--with-cydia` to also install native iOS 6 Cydia 1.1.30 on the iOS 6 Home Screen):

```bash
./install.sh 192.168.4.51 --with-cydia
```

### Installer Options

| Flag | Description |
| :--- | :--- |
| `--ipsw <path>` | Custom path to `iPad2,1_6.1.3_10B329_Restore.ipsw` |
| `--key <path>` | SSH private key for `root@<host>` (otherwise prompts for password once using SSH ControlMaster) |
| `--skip-build` | Skip recompiling tweaks/binaries and use existing files in `build/` |
| `--with-cydia` | Install/upgrade native iOS 6 **Cydia 1.1.30** onto the iOS 6 Home Screen while preserving the cold-boot guard |

When installation completes, your Apple TV main menu will reload with the **bright0nTV** icon ready to launch.

---

## Controls & Usage

- **Switch to iOS 6:** Click the **bright0nTV** tile on the Apple TV 5.3 main menu (or via SSH: `/usr/local/bin/ios4atv-switch ios6`).
- **Switch back to Apple TV:** Open the **bright0nTV** app on the iOS 6 Home Screen; it switches right away (or via SSH: `/usr/local/bin/ios4atv-switch tvos`).
- **Pair a Bluetooth Mouse / Keyboard:**
  - In Apple TV 5.3, go to **Settings → General → Bluetooth**. Bluetooth mice now appear in the list and auto-pair with PIN `0000`.
  - In iOS 6, go to **Settings → Bluetooth**.
- **Home and Lock on a Keyboard:** Press **Esc** for Home (double press = App Switcher) and **Eject** to lock.
- **Re-run iOS 6 Setup:** **Settings > bright0nTV > Re-run iOS 6 Setup**.
- **Per-App 4:3 Mode (`1024×768 → 960×720`):** Create `/var/mobile/Library/Preferences/com.ios4atv.prefs.plist` with `GlobalFourThree = true` or a `FourThreeApps` dictionary mapping bundle IDs to `true`.
- **Real `1024×768` output (experimental):** asks the TV for a true 4:3 iPad-sized picture, so the Home Screen, apps, keyboard, and alerts share one iPad-sized screen with no per-app resizing. It only works if your TV offers that mode. Run these over SSH while in iOS 6:

  ```bash
  /usr/local/bin/ios4atv-switch display try     # this time only; any later restart goes back to 1280x720
  /usr/local/bin/ios4atv-switch display keep    # use it every time iOS 6 starts
  /usr/local/bin/ios4atv-switch display 720p    # turn it off
  /usr/local/bin/ios4atv-switch display status  # what the TV offers and what was chosen
  ```

  The Home Screen, apps and keyboard then lay out in landscape. If the picture is upside down, write `90` to `/var/mobile/Library/Preferences/com.ios4atv.display.rotation`; write `off` there to leave iOS in portrait. Either takes effect at the next restart of `SpringBoard`.

  If the picture disappears, run `display 720p`, or unplug the power to return to stock Apple TV. If the picture is stretched, set the TV's aspect ratio to 4:3.

---

## Troubleshooting

- **Restarting SpringBoard without a black screen:** Always restart **only** `SpringBoard` while `backboardd` is already running:
  ```bash
  killall -9 SpringBoard
  ```
  *(Killing `backboardd` and `SpringBoard` at the exact same instant can race HDMI display bring-up and leave a black screen with just the clock/cursor; running `killall -9 SpringBoard` immediately restores it.)*
- **Accidentally enabled Airplane Mode (lost Bluetooth/Wi-Fi):** Connect over Ethernet SSH and run:
  ```bash
  cat << 'EOF' > /var/preferences/SystemConfiguration/com.apple.radios.plist
  <?xml version="1.0" encoding="UTF-8"?>
  <!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">
  <plist version="1.0">
  <dict><key>AirplaneMode</key><false/></dict>
  </plist>
  EOF
  /bin/launchctl unload /System/Library/LaunchDaemons/com.apple.BTServer.plist
  /bin/launchctl load /System/Library/LaunchDaemons/com.apple.BTServer.plist
  killall -9 wifid
  ```
- **Need to return to stock Apple TV immediately:** Unplug power and plug it back in — the cold-boot guard in `/usr/libexec/cydia/startup` automatically restores stock Apple TV 5.3.
- **Check live logs:**
  - Core tweak / `backboardd` / `SpringBoard`: `/var/mobile/Library/Preferences/ios4atv_debug.log`
  - Bluetooth mouse & Apple TV appliance loader: `/tmp/btmouse.log`
  - Live switcher: `/private/var/ios6/switch.log`

---

## Project Layout

```text
iOS4aTV/
├── install.sh                      # One-command macOS installer for jailbroken Apple TV 2
├── README.md                       # This guide
├── tweaks/
│   ├── core/iOS4aTV.c              # MobileGestalt/iPad spoof, backboardd cache injection, Esc->Home, Eject->Lock,
│   │                               # PreferenceBundles dyld_shared_cache fix, widescreen nav bar fix, HDMI never-blank
│   ├── btmouse/BTMouseEnabler.c    # BTServer mouse enabler + MouseSupport bridge + Apple TV iOS6.appliance loader
│   ├── btmouse/librocketbootstrap.c# RocketBootstrap compatibility shim for MouseSupport/hidsupport
│   ├── switcher_cli/ios4atv_switch.c # Setuid-root live switcher (ios6 <-> tvos)
│   ├── switcher_ios/SwitchToTV.c   # iOS 6 "Apple TV" switcher app binary
│   └── stubs/                      # armv7-ios6.0 .tbd link stubs
├── build/                          # Compiled binaries, SwitchToTV.app, iOS6.appliance, icons, K66AP.plist, LaunchDaemons
├── scripts/
│   ├── install_on_atv.sh           # On-device installer invoked by install.sh
│   └── bin/                        # Helper tools (dmg, ldid, iproxy, etc.)
└── donor/                          # Decrypted/mounted iPad2,1 6.1.3 donor rootfs + keys_10B329.json
```
