<div align="center">

<img src="docs/logo.svg" width="96" alt="ClaudeBox Logo">

# ClaudeBox

**No-Root On-Device Isolated Container for Android 14–16 (ARM64)**

[简体中文](README.md) | English

[![License: GPL-3.0](https://img.shields.io/badge/License-GPL--3.0-blue.svg)](https://github.com/Flysky701/ClaudeBox/blob/main/LICENSE)
[![Release](https://img.shields.io/badge/Release-v1.0.0--rc.1-D97757.svg)](https://github.com/Flysky701/ClaudeBox/releases/latest)
[![Platform](https://img.shields.io/badge/Android%2014%E2%80%9316%20%C2%B7%20ARM64-2B7A57.svg)](https://github.com/Flysky701/ClaudeBox)
[![No Root](https://img.shields.io/badge/No%20Root-4B5563.svg)](https://github.com/Flysky701/ClaudeBox)

<br>

[![Download APK](https://img.shields.io/badge/Download-ClaudeBox%20ARM64%20APK-D97757?style=for-the-badge&logo=android&logoColor=white)](https://github.com/Flysky701/ClaudeBox/releases/latest/download/ClaudeBox-v1.0.0-rc.1-arm64-v8a.apk)
[![GitHub Releases](https://img.shields.io/badge/Releases-Latest%20Release-1C1B19?style=for-the-badge&logo=github&logoColor=white)](https://github.com/Flysky701/ClaudeBox/releases/latest)

</div>

ClaudeBox is an independently built, open-source on-device Android isolation container for ARM64 devices without root access. The current release is `1.0.0-rc.1` (`versionCode = 10001`), with application ID `io.github.flysky701.claudebox` and preflight probe package `io.github.flysky701.claudebox.preflightprobe`. Complete corresponding source code is distributed under GNU GPL v3.0.

> [!IMPORTANT]
> **Independent Open-Source & Non-Affiliation Notice**
> - ClaudeBox is an independent open-source project with **no affiliation, partnership, or endorsement** from Anthropic, Google, or any closed-source commercial virtualization vendor. All trademarks belong to their respective owners.
> - Neither this repository nor any built APK distributes proprietary APKs such as Google Play or Claude; device owners must obtain and import those packages independently.
> - Open-source build components (`microG Services`, `ByteHook`, and `ShadowHook`) are version-pinned and verified against recorded SHA-256 digests (see [bundle.lock.json](bundle.lock.json) and [rebuild.py](rebuild.py)).
> - Due to container compatibility constraints, the app uses `targetSdk = 28` along with native PLT/Inline hooks and process isolation, which some security scanners or Play Protect may flag as false positives. Guest and host processes share the same Android app sandbox and UID, so isolation is bounded by that sandbox. See [SECURITY.md](SECURITY.md) for full details.

---

## Download & Install

- **Direct Signed APK Download (ARM64, ready to install)**: [`ClaudeBox-v1.0.0-rc.1-arm64-v8a.apk`](https://github.com/Flysky701/ClaudeBox/releases/latest/download/ClaudeBox-v1.0.0-rc.1-arm64-v8a.apk)
- **Release Notes & All Versions**: [GitHub Releases (Latest)](https://github.com/Flysky701/ClaudeBox/releases/latest)
- **Verification Digests (`v1.0.0-rc.1`)**:
  - APK SHA-256: `bae1ae7d7a91fe19475459d830c036a345dcc092e164ff2f10cd804136c0d4c3`
  - Official Release Signing Cert SHA-256: `2a93932abd69c992e3f3977c4f88e6c5ac2f74559e1f266e26d6430b2ed7d223`
- If a self-signed or debug-signed build is already installed, uninstall it before installing the official signed APK; future official releases will keep the same signing key for seamless in-place upgrades. Prefer to build yourself? See [Build from Source](#build-from-source).

---

## Core Capabilities

- **Fail-Closed VPN Binding & IPv4 Exit Lock**
  - Binds guest default network connectivity and system DNS to the active VPN; any VPN disconnect or switch immediately terminates guest processes, independent of preflight cache settings.
  - Verifies the public IPv4 egress through the active VPN via `icanhazip.com` or `ipify` and resolves region/timezone metadata for the verified address via `ipwho.is`, with optional manual overrides for space language and timezone.
  - Enforces pre-launch permission and VPN coverage checks with configurable check caching (`0–24` hours, default `12` hours; set to `0` to disable caching).
- **4-Layer Privacy Isolation Stack (SIM / VPN / Timezone / WebView)**
  - Coordinates SIM/carrier masking, network/tunnel interface filtering, and timezone consistency across four layers: Java/Binder framework proxies, native PLT/Inline hooks, child-process `LD_PRELOAD`, and Chromium WebView.
  - Native VPN interface filtering registers only a `getifaddrs` hook and filters tunnel interfaces strictly after confirming that both original `getifaddrs` and `freeifaddrs` resolve from the same `libc.so`—without relying on device-specific `libc` fingerprints.
  - Extends privacy gating and child preloading across Android 14–16 (API 34–36) ARM64 devices, plus structural timezone monitor discovery and renderer pre-warming for Android 13+ modern Chromium WebView (156–158 and compatible successors).
- **In-Space Preflight Self-Check with Outer Positive Control**
  - Embeds a source-built, SHA-256-verified probe APK (`io.github.flysky701.claudebox.preflightprobe`) executed serially inside a transparent background window, cleaning up prior probe instances, callbacks, and WebViews before each run.
  - Evaluates in-space SIM, VPN, network egress, property, child-process, and timezone readings against outer host positive-control measurements, accepting only complete reports matching the active session request ID and probe version while rejecting runs if the network or environment changes mid-check.
- **One-Click Pinned microG & Verified App Import**
  - One-click microG setup verifies and installs the pinned, upstream-signed `microG Services` APK with device registration and Google Play billing compatibility enabled.
  - Imports apps from installed packages or local files, including full version-matched, originally signed Claude ARM64 Split APKs and signature-verified Google Play; supports search by app name or package ID, and removing a guest app leaves host apps untouched.
- **Lean Zero-AndroidX Native UI with R8 Shrinking**
  - Built purely with native Android Views and Java 17—Release dependencies exclude AndroidX, Material Components, toml4j, and Gson completely—with R8 code and resource shrinking enabled.
- **Strict APK Signature Enforcement & Container Hardening**
  - Enforces APK content signature verification (`skipVerify = false`) uniformly on Android 9+ (including Android 14–16), rejects unsigned or invalidly signed packages, and blocks package updates on any signature mismatch.
  - Hardens `FileProvider` path/authority checks, `UnixFileSystemHook` / `JniHook` boundaries, and pre-install/post-install SHA-256 verification for both bundled apps and the preflight probe.

---

## 4-Layer Isolation Architecture

```mermaid
flowchart TD
    Host["ClaudeBox Host Container (io.github.flysky701.claudebox · No Root)"]
    Gate["Launch Gate: Permission Check + VPN Coverage + IPv4 Exit Lock"]
    Probe["In-Space Preflight Probe (io.github.flysky701.claudebox.preflightprobe · Outer Positive Control)"]

    Host --> Gate
    Gate --> Probe
    Probe -->|"Fresh Session Passed / Valid Cache"| GuestEnv

    subgraph GuestEnv["Isolated Guest Space (ARM64 · Android 14–16)"]
        direction TB
        L1["L1 · Java / Binder Framework — Telephony SIM Masking · ConnectivityManager Sanitization · Libcore.os Filter · Timezone & Locale"]
        L2["L2 · Native PLT / Inline Hook — libcage_privacy.so · ByteHook / ShadowHook · Property & getifaddrs Tunnel Filter"]
        L3["L3 · Child Process LD_PRELOAD — ChildPolicy · libcage_child_properties.so · Propagates SIM & Timezone Policy to Children"]
        L4["L4 · Chromium WebView Timezone — WebViewTimezone Structural Discovery · Pre-Engine Monitor & Renderer Warmup (API 33+)"]
        Apps["Guest Apps & Services — Pinned microG Services · Verified Google Play · Claude ARM64 Split APKs"]

        L1 --> L2
        L2 --> L3
        L3 --> L4
        L4 --> Apps
    end

    Apps -->|"Default Network & DNS Locked"| VPN["Active VPN Tunnel (Disconnect or Switch Terminates Guest)"]
```

---

## Quick Start

1. **Prerequisites**
   - An **Android 14–16 (ARM64 / `arm64-v8a`)** device (no root required).
   - Download and install the signed [`ClaudeBox-v1.0.0-rc.1-arm64-v8a.apk`](https://github.com/Flysky701/ClaudeBox/releases/latest/download/ClaudeBox-v1.0.0-rc.1-arm64-v8a.apk) from [GitHub Releases](https://github.com/Flysky701/ClaudeBox/releases/latest) (or [build and sign from source](#build-from-source)), and keep sensitive permissions (such as Phone) denied.
   - In Android system VPN settings, enable **Always-on VPN** and **Block connections without VPN**, ensuring your VPN covers `io.github.flysky701.claudebox`.
2. **Connect VPN & Bind Exit IP**
   - Connect your VPN, open ClaudeBox, and go to **Exit Binding** to verify your public IPv4 address and lock the corresponding region and timezone (or apply manual language/timezone overrides if desired).
3. **One-Click microG & Google Account**
   - Run **One-Click microG Setup** inside ClaudeBox to install the verified microG Services package and enable device registration and Play billing support, then sign in to your Google account inside the space.
4. **Import Google Play & Claude**
   - Obtain official packages independently and import signature-verified Google Play alongside the full version-matched Claude ARM64 Split APKs from installed apps or local files.
5. **Run Preflight Check & Launch**
   - Run the in-space **Preflight Check** from the home screen or Checks page and confirm all required checks pass before launching Claude.
   - Sign in to Claude inside the space following its official login screen.

---

## Compatibility & Verification Boundary

| Capability / Module | Scope & API Gate | Current Status & Verification Boundary |
| --- | --- | --- |
| **Privacy Isolation Stack & Child Preload** | Android 14–16 (API 34–36) · ARM64 (`arm64-v8a`) | Verified on **Xiaomi 15 Pro (Android 16 / API 36, ARM64)** with full 4-layer privacy stack active and **16/16** in-space preflight checks passing (with language/region check active; 15/15 prior, 0 crashes); **Android 14 / 15 and broader multi-OEM testing pending** |
| **Chromium WebView Timezone Isolation** | Android 13+ (API 33+) · WebView 156–158+ | Passed `webview.ARMED_BEFORE_ENGINE` and WebView timezone preflight check on Xiaomi 15 Pro (Android 16) (a cold check right after an app update can occasionally require one re-check due to isolated renderer startup timing); first-script timing still varies across WebView builds and OEMs |
| **microG Signature Compatibility** | Android 15+ (API 35+) | Scoped strictly to guest `PackageManager` queries for verified microG packages without altering archive verification or package storage; verified on Xiaomi 15 Pro (Android 16) through one-click microG setup, Google account sign-in, and Claude Google One-Tap; **Android 15 and broader multi-OEM testing pending** |
| **Android 16 Account & DroidGuard Compat** | Android 16 (API 36) | Includes `MicrogNativeBinderCompat`, `MicrogKeystoreCompat` (AndroidKeyStore platform algorithm restoration), and guest account bridge compatibility; verified end-to-end on **Xiaomi 15 Pro (Android 16)** across bundled `microG Services` auto-install, one-click setup (Device Registration + Play Billing compat), in-space Google account sign-in, and Claude Google One-Tap sign-in; **broader multi-OEM testing pending** |
| **App Import & In-Space Play Downloads** | In-space Google Play · Claude ARM64 Split APKs | Official single-APK Google Play import and original Claude ARM64 split archive (`.xapk`/`.apks`/`.zip`) import & launch verified on Xiaomi 15 Pro (Android 16); **known limitation**: direct downloads of Claude inside in-space Google Play can remain pending (`保留中`) under virtualized `JobScheduler` constraints on Android 16—importing the original Claude split archive via **Add App → Import Claude Split Package** works directly |
| **Independent Build & End-to-End Verification** | `1.0.0-rc.1` · `io.github.flysky701.claudebox` | Clean source build (local random `probe.p12` signs the probe APK, so builds are not byte-identical), pure-Java policy tests (17/17), and security audit passed; **Xiaomi 15 Pro (Android 16 / API 36, ARM64)** passed cold install, microG setup, Google sign-in, **16/16 preflight self-check**, Claude split import, and sign-in to Claude chat home (0 crashes); **Android 14 / 15 & broader multi-OEM matrix pending** |
| **Claude Google One-Tap Login** | Google One-Tap / Play Integrity | Verified end-to-end on **Xiaomi 15 Pro (Android 16)** (`Continue with Google` completed into Claude chat home via microG `IdentityCredentialApiService` + `GuestPendingActivity` with `uidMatches=true`, and Play Billing automatically linked the in-space Google account); behavior still depends on the device and Play Integrity environment and varies across devices |
| **Google Play Real Billing** | Signature-verified Google Play in space | In-space Play Billing account linkage observed, while **real payment charging and receipt redemption remain unverified** |

---

## Build from Source

### Prerequisites

- **Python** 3.12+
- **JDK** 17
- **Android SDK Platform** 36
- **Android SDK Build-Tools** 36.1.0
- **Android NDK** 27.0.12077973
- **Android SDK CMake** 3.31.6

### Build Command

From the repository root, run (replacing placeholders with your local tool paths):

```bash
python rebuild.py --sdk <Android-SDK> --jdk <JDK-17>
```

Optional flags:

- `--microg <APK>`: Supply a pre-downloaded pinned microG Services APK; the script still verifies its SHA-256 digest against `bundle.lock.json`.
- `--privacy-deps <dir>`: Supply local copies of `libbytehook.so`, `libshadowhook.so`, and `libshadowhook_nothing.so`; verified against `PRIVACY_LIBS` SHA-256 digests and ARM64 ELF headers in `rebuild.py`. When omitted or incomplete, the script verifies the official Maven Central AARs against `PRIVACY_AARS` and extracts the ARM64 libraries. See [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md).
- `--offline`: Pass `--offline` to Gradle to reuse cached dependencies. For a fully offline build, also supply `--microg` and `--privacy-deps` (or pre-populate the corresponding caches).

The unsigned Release APK is written to:

```text
app/build/outputs/apk/release/
```

Sign the APK with your own keystore before installation, and reuse the same signing key when upgrading the same application ID (`io.github.flysky701.claudebox`).

### Pure-Java Policy Tests

[verification/CheckPolicyTest.java](verification/CheckPolicyTest.java) runs without the Android SDK or a device, covering `CheckPolicy.allowsLaunch` permission/VPN combinations and `CheckPolicy.reusable` 0–24h cache boundaries, environment changes, and device reboots.

> [!NOTE]
> While the public Application ID is `io.github.flysky701.claudebox`, the internal Java package of `CheckPolicy.java` and `CheckPolicyTest.java` intentionally remains `io.github.flysky701.opencage`. Keep the source file path and fully qualified class name aligned when compiling and running.

**Windows PowerShell:**

```powershell
$classes = Join-Path ([System.IO.Path]::GetTempPath()) ('claudebox-check-' + [guid]::NewGuid())
New-Item -ItemType Directory -Path $classes | Out-Null
javac -encoding UTF-8 -d $classes `
  app/src/main/java/io/github/flysky701/opencage/CheckPolicy.java `
  verification/CheckPolicyTest.java
java -cp $classes io.github.flysky701.opencage.CheckPolicyTest
```

**Linux / macOS:**

```bash
classes=$(mktemp -d)
javac -encoding UTF-8 -d "$classes" \
  app/src/main/java/io/github/flysky701/opencage/CheckPolicy.java \
  verification/CheckPolicyTest.java
java -cp "$classes" io.github.flysky701.opencage.CheckPolicyTest
```

---

## Security, Third-Party Notices & License

- **Security Boundaries & Reporting**: See [SECURITY.md](SECURITY.md) for sandbox boundaries, build input checks, APK signature enforcement, the zero-JNI `@CriticalNative` `BinderHook` design, and private vulnerability reporting instructions.
- **Third-Party Notices & Checksums**: See [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md) and the bundled notice file [app/src/main/assets/bundle/NOTICE.txt](app/src/main/assets/bundle/NOTICE.txt).
- **License**: Distributed under the **GNU General Public License v3.0** — see [LICENSE](LICENSE).
- **Issues & Feedback**: Report general bugs or feature requests via [GitHub Issues](https://github.com/Flysky701/ClaudeBox/issues). Keep security vulnerability details private as described in [SECURITY.md](SECURITY.md).
