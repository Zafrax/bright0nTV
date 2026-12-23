# bright0nTV ㅤㅤㅤ <img src="build/SwitchToTV.app/Icon-72.png" width="40" height="40" alt="bright0nTV icon">



Run stock **iOS 6.1.3 (iPad UI)** alongside **Apple TV Software 5.3** on a jailbroken **Apple TV 2nd Generation (`AppleTV2,1` / `K66AP`, build `10B809`)** — with **instant live switching** (no reboot, no boot-chain modifications) and a cold-boot safety guard that always boots cleanly into stock Apple TV on power cycle.

NOTICE : this is (if not very noticeable already) vibecoded, I personally have tested all of this code, but currently do not know how to write any of this and could be unstable in places I haven't tested. at worst all you should need is a restore if things go bad. 

also if you're curious on how I came up on the name I simply searched up the codename of iOS 6.1.x and slapped on tv so there you go.

**use at your own risk.**

## Features

- **Instant Live Dual-Boot Switching (No Reboot)**
  - **Apple TV → iOS 6:** Click the **bright0nTV** tile right on the Apple TV 5.3 main menu (`iOS6.appliance` + `BRApplianceManager` whitelist bypass).
  - **iOS 6 → Apple TV:** Tap the **bright0nTV** app (`SwitchToTV.app`) on the iOS 6 Home Screen.
  - **Brick-Proof Cold-Boot Guard:** A startup guard in `/usr/libexec/cydia/startup` restores `/Applications` and `/System/Library/Fonts` on every power cycle, so unplugging the Apple TV always boots cleanly into stock Apple TV 5.3.
  - **Switching screen:** A logo shows while it switches, instead of plain black. The TV can still go black for a moment when the resolution changes.
- **A Real 4:3 iPad Screen**
  - Asks the TV for a true `1024×768` picture, and iOS 6 lays everything out as a landscape iPad: Home Screen, apps and keyboard, with nothing cut off or resized. It's off by default and needs a TV that offers this mode. See [Turn on the iPad screen](#turn-on-the-ipad-screen).
  - Without it, iOS 6 runs at `1280×720`, with an optional 4:3 mode per app.
- **Full Stock iPad iOS 6.1.3 UI & Apps**
  - Uses a private iPad2,1 6.1.3 (`10B329`) `dyld_shared_cache_armv7` injected per-app via `backboardd` without polluting system daemons or `sshd`.
  - Working **Settings** pages, silver iPad title bars, wallpapers, system sounds, and Lock Screen plugins.
  - **Picture Frame when idle:** When iOS 6 goes idle, it shows the Lock Screen and then a slideshow of your photos instead of a black screen. Locking it yourself stays on the Lock Screen.
  - The **Melder** package manager on the iOS 6 Home Screen, with **Cydia 1.1.30** as an option.
- **Mouse, Keyboard, & Remote**
  - **Bluetooth mouse:** Pair one from Apple TV's Bluetooth settings (PIN `0000` is entered for you). It works through `MouseSupport` and `libhidsupport`.
  - **Magic Mouse 1 scrolling:** Slide a finger on the mouse to scroll or to swipe between pages.
  - **Keyboard:** **Esc** is Home and **Eject** is Lock.
  - **Apple Remote:** Moves the pointer, taps, scrolls and unlocks. See [Controls](#controls).
  - **Swipe or tap to unlock:** Choose in **Settings > bright0nTV**. Swipe is the default.

---

## Requirements

1. **Apple TV 2nd Generation (`AppleTV2,1`)** on **Apple TV Software 5.3 (iOS 6.1.4, build `10B809`)**, jailbroken with [Legacy iOS Kit](https://github.com/LukeZGD/Legacy-iOS-Kit), with these packages:
   - **OpenSSH** (`root` password `alpine` by default, or an SSH key)
   - **Cydia Substrate** (`mobilesubstrate`)
   - **Link Identity Editor** (`ldid`)
   - **MouseSupport** (`jp.ashikase.mousesupport`, which pulls in `libhidsupport`)
   - **PreferenceLoader** (`preferenceloader`), for the bright0nTV page in Settings and for MouseSupport
   - **Cydia** (`cydia`), for the power cut check
   - *(The installer checks for the last five and installs what's missing with `apt-get`.)*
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

Or specify the Apple TV's IP address directly (and optionally `--with-cydia` to add Cydia next to Melder):

```bash
./install.sh <apple-tv-ip> --with-cydia
```

### Installer Options

| Flag | Description |
| :--- | :--- |
| `--ipsw <path>` | Custom path to `iPad2,1_6.1.3_10B329_Restore.ipsw` |
| `--key <path>` | SSH private key for `root@<host>` (otherwise prompts for password once using SSH ControlMaster) |
| `--skip-build` | Skip recompiling tweaks/binaries and use existing files in `build/` |
| `--with-cydia` | Also put **Cydia 1.1.30** on the iOS 6 Home Screen |
| `--no-melder` | Don't put **Melder** on the iOS 6 Home Screen |

When installation completes, your Apple TV main menu will reload with the **bright0nTV** icon ready to launch.

---

## Usage

- **Switch to iOS 6:** Click the **bright0nTV** tile on the Apple TV main menu (or over SSH: `/usr/local/bin/ios4atv-switch ios6`).
- **Switch back to Apple TV:** Open the **bright0nTV** app on the iOS 6 Home Screen (or over SSH: `/usr/local/bin/ios4atv-switch tvos`).
- **Pair a mouse or keyboard:** In Apple TV, go to **Settings → General → Bluetooth**. In iOS 6, go to **Settings → Bluetooth**.
- **Re-run iOS 6 Setup:** **Settings > bright0nTV > Re-run iOS 6 Setup**.

### Controls

| | Home | Lock | Tap | Scroll |
| :--- | :--- | :--- | :--- | :--- |
| **Keyboard** | Esc (twice for the app switcher) | Eject | | |
| **Magic Mouse 1** | | | Click | Slide a finger |
| **Apple Remote** | Menu | Play/Pause | Center button | Push the pointer against an edge of the screen |

- The remote's arrows move the pointer, faster while held. The center button also unlocks.
- After a restart, press another button on the remote once before Play/Pause locks. A keyboard's Play/Pause key keeps controlling media.

### Turn on the iPad screen

Run these over SSH while in iOS 6:

```bash
/usr/local/bin/ios4atv-switch display try     # this time only; any later restart goes back to 1280x720
/usr/local/bin/ios4atv-switch display keep    # use it every time iOS 6 starts
/usr/local/bin/ios4atv-switch display 720p    # turn it off
/usr/local/bin/ios4atv-switch display status  # what the TV offers and what was chosen
```

- **No picture:** Run `display 720p`, or unplug the power to return to stock Apple TV.
- **Stretched picture:** Set the TV's aspect ratio to 4:3.
- **Upside down:** Write `90` to `/var/mobile/Library/Preferences/com.ios4atv.display.rotation`. Write `off` there to keep iOS in portrait. Either takes effect at the next restart of `SpringBoard`.

### 4:3 mode per app at 1280×720

Create `/var/mobile/Library/Preferences/com.ios4atv.prefs.plist` with `GlobalFourThree = true`, or with a `FourThreeApps` dictionary mapping bundle IDs to `true`.

---

## Known Limits

- Game Center crashes when it opens.
- Setup and other portrait-only apps haven't been checked on the turned iPad screen.
- With the iPad screen on and rotation set to `off`, the bottom 48 points can't be clicked.
- The mouse pointer hides after 5 seconds without use. This only works with the MouseSupport version this was written for.
- Finger scrolling is only for the first Magic Mouse.
- The on-screen keyboard stays hidden while a Bluetooth keyboard is connected, as on a real iPad.
- Picture Frame doesn't zoom in on faces unless you turn that on in Settings, because face detection doesn't work on the Apple TV.
- Don't remove these packages in Melder or Cydia:
  - **Cydia** (`cydia`): it runs the check that brings back Apple TV mode after a power cut. The installer adds it even without `--with-cydia`, which only controls the app on the iOS 6 Home Screen.
  - **PreferenceLoader** (`preferenceloader`): MouseSupport depends on it, so removing it removes the mouse too.
- Tweaks that use RocketBootstrap get bright0nTV's own copy, which does the same as the real one on iOS 6. Installing or removing the RocketBootstrap package doesn't touch it, so the mouse keeps working.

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
- **Magic Mouse doesn't scroll:** If turning scrolling on ever crashes Bluetooth, it stays off until you delete `/tmp/com.ios4atv.magicmouse.trying`.
- **Need to return to stock Apple TV immediately:** Unplug power and plug it back in — the cold-boot guard in `/usr/libexec/cydia/startup` automatically restores stock Apple TV 5.3.
- **Check live logs:**
  - Core tweak / `backboardd` / `SpringBoard`: `/var/mobile/Library/Preferences/ios4atv_debug.log`
  - Bluetooth mouse & Apple TV appliance loader: `/tmp/btmouse.log`
  - Live switcher: `/private/var/ios6/switch.log`

---

## Project Layout

```text
bright0nTV/
├── install.sh                        # One-command macOS installer for a jailbroken Apple TV 2
├── README.md                         # This guide
├── tweaks/
│   ├── core/iOS4aTV.c                # iPad identity, 1024x768 screen, switching screen, keys and remote,
│   │                                 # scrolling, Lock Screen and Picture Frame, Settings fixes
│   ├── btmouse/BTMouseEnabler.c      # Bluetooth mice, Magic Mouse touches, Apple TV menu tile loader
│   ├── btmouse/librocketbootstrap.c  # RocketBootstrap shim for MouseSupport/libhidsupport
│   ├── settings/                     # The bright0nTV page in Settings
│   ├── switcher_cli/ios4atv_switch.c # Setuid-root live switcher (ios6 <-> tvos) and display modes
│   ├── switcher_ios/SwitchToTV.c     # The bright0nTV app that switches back to Apple TV
│   └── stubs/                        # armv7 iOS 6 link stubs
├── build/                            # Compiled binaries, app, menu tile, logos and LaunchDaemons
├── scripts/
│   ├── install_on_atv.sh             # On-device installer run by install.sh
│   └── bin/                          # Helper tools
└── donor/                            # Decryption keys, and the iPad firmware once mounted
```
