# AyuGram

![AyuGram Logo](.github/AyuGram.png) ![AyuChan](.github/AyuChan.png)

[ **English** | [简体中文](README-ZH.md) ]

An enhanced standalone **AyuGram Desktop** build based on **Telegram Desktop 7.4.6**, adding LLM/DeepL translation, secret-safe settings backup, moderation and safety helpers, configurable URL hygiene, and cross-platform performance and CI improvements.

> This repository (`smysle/AyuGram`) is an independent build derived from upstream [AyuGram Desktop](https://github.com/AyuGram/AyuGramDesktop) and [Telegram Desktop](https://github.com/telegramdesktop/tdesktop).

## Features

### Core AyuGram Features

- **Flexible Ghost Mode**: Granular toggles for read receipts, story views, online status, upload progress, offline-after-online packets, and scheduled/silent sending
- **Anti-Recall & Message History**: SQLite-backed archive of deleted and edited messages
- **Message Filters**: Regex and keyword filtering per chat or globally
- **Customization & Privacy**: Font customization, Streamer Mode, Local Telegram Premium, Material switches, custom app icons, and enhanced appearance
- **macOS Interactions**: Media preview and quick reactions on Force Click

For general upstream AyuGram usage, see the upstream [AyuGram Documentation](https://docs.ayugram.one/desktop/).

### Enhancements in This Edition

- **Upgraded Translation Pipeline**
  - **DeepL & LLM Providers**: Added **DeepL** (Free API, Pro API, and custom DeepLX endpoints with formality options) and **LLM** (OpenAI Chat Completions, OpenAI Responses API, Anthropic Messages, and custom endpoint URLs) alongside Telegram, Google, Yandex, and Native translators
  - **LLM Controls**: Comma-separated multi-key rotation, configurable temperature and optional custom prompt guidance, optional prior-message context, `/models` discovery, and built-in connection testing
  - **Dual-Language & Draft Translation**: Inline **Keep Original Text** display alongside translations, plus **Translate Draft** directly from the compose/send menu
  - **Formatting & Proxy Support**: UTF-16 entity-preserving HTML codec (retains links, bold/italic, code, spoilers, and custom emoji) and HTTP requests honoring the app's configured SOCKS5 / HTTP / system proxy
- **Secret-Safe Settings Backup**
  - **Diff-Based JSON Export & Import**: Exports only non-default settings and validates imports with restart detection when required
  - **Isolated Key Storage**: DeepL and LLM API keys are stored separately in `tdata/ayu_secrets.json` (`0600` permissions on Unix) and are **never included** in exported settings files
- **Chat, Moderation & Safety Tools**
  - **Hide Replies to Blocked Users**: Locally resolves and hides incoming replies targeting blocked or shadow-banned users without extra network requests
  - **Filter ReDoS Warning**: Probes filter regular expressions for catastrophic backtracking before saving
  - **Batch Delete Own Messages**: Delete your own messages in a chat by time window (last 24 hours, 7 days, 30 days, or all time)
  - **Quick Context Actions**: Quick Admin Actions on chat/avatar context menus, **Set Reminder** on messages, and **Delete Downloaded File** directly from message actions
  - **Display & Download Guards**: Show original forwarded message date, show poll vote counts before voting, and block dangerous auto-downloads
- **URL Hygiene & Link Preview Rules**
  - **URL Tracking Parameter Stripper**: Removes tracking query parameters from links
  - **Configurable Link Preview Rules**: Exact-host and bounded ICU regex rewrite rules (`host=replacement` or `regex:pattern=replacement`) with an in-app editor and default reset
- **Performance & Build Hygiene**
  - Reduced overhead in AyuGram SQLite queries, regex filter hot paths, background worker execution, settings persistence, and MessageShot previews
  - Fixed strict-warning (`-Werror` / `/WX`) compilation across GCC, MSVC, and Apple Clang

<details>
  <summary><strong>Preview</strong></summary>
  <table>
    <tr>
      <td><img src=".github/demos/demo1.png" width="268" alt="Preferences"></td>
      <td><img src=".github/demos/demo2.png" width="268" alt="AyuGram Options"></td>
      <td><img src=".github/demos/demo3.png" width="268" alt="Message Filters"></td>
    </tr>
    <tr>
      <td><img src=".github/demos/demo4.png" width="268" alt="Appearance"></td>
      <td><img src=".github/demos/demo5.png" width="268" alt="Chats"></td>
    </tr>
  </table>
</details>

## Downloads

Prebuilt Release packages and `SHA256SUMS.txt` are published on the [Releases page](https://github.com/smysle/AyuGram/releases).

> **Note on updates**: Built-in autoupdate is disabled in release builds (`DESKTOP_APP_DISABLE_AUTOUPDATE=ON`). Watch the [Releases page](https://github.com/smysle/AyuGram/releases) for new versions and update manually.

### macOS

- Download `AyuGram-<tag>-macos-arm64.dmg` (the architecture suffix matches the build runner, currently Apple Silicon `arm64`).
- Open the `.dmg` and drag `AyuGram.app` into `Applications`.
- Release builds are ad-hoc signed rather than notarized with an Apple Developer certificate. If macOS Gatekeeper blocks the first launch, allow it in **System Settings → Privacy & Security** or run:

```bash
xattr -dr com.apple.quarantine /Applications/AyuGram.app
```

### Windows (x64)

- Download `AyuGram-<tag>-windows-x64.zip`.
- Extract the archive (it unpacks into an `AyuGram/` folder) and launch `AyuGram\AyuGram.exe`.
- Keep the accompanying `modules/` directory alongside `AyuGram.exe`.

### Linux (x64)

- Download `AyuGram-<tag>-linux-x64.tar.gz`.
- Extract the archive (it unpacks into an `AyuGram/` directory) and run `./AyuGram/AyuGram`.
- Keep the `TelegramHelpers/` subdirectory (containing `TelegramWidgetHelper`) alongside the `AyuGram` binary intact; its executable integrity is verified at runtime.

### Checksum Verification

Verify downloaded archives against `SHA256SUMS.txt` from the same release:

```bash
# macOS
shasum -a 256 -c SHA256SUMS.txt --ignore-missing

# Linux
sha256sum -c SHA256SUMS.txt --ignore-missing
```

> **Third-party package managers**: Packages in Winget, Scoop, Homebrew Cask, AUR, Nixpkgs, RPM Fusion, and Flatpak distribute upstream `AyuGram/AyuGramDesktop`, not this standalone build.

## Building from Source & Release CI

### Local Builds

Follow the platform build guides in this repository (and obtain API credentials via [docs/api_credentials.md](docs/api_credentials.md)):

- macOS: [docs/building-mac.md](docs/building-mac.md)
- Windows: [docs/building-win.md](docs/building-win.md)
- Linux: [docs/building-linux.md](docs/building-linux.md)

### GitHub Actions Release Workflow

Cross-platform Release builds are defined in [.github/workflows/release.yml](.github/workflows/release.yml) and run on `v*` tag pushes or manual `workflow_dispatch`:

- Configure your own `TDESKTOP_API_ID` and `TDESKTOP_API_HASH` in **Repository Settings → Secrets and variables → Actions** (see [docs/api_credentials.md](docs/api_credentials.md)).
- If those secrets are not set, the workflow falls back to the open Telegram Desktop API credentials; set your own credentials for production forks or builds.
- Successful runs build macOS, Windows x64, and Linux x64 Release packages, generate `SHA256SUMS.txt`, and publish them to GitHub Releases.

## Credits

### Upstream Clients

- [AyuGram Desktop](https://github.com/AyuGram/AyuGramDesktop) (`@Radolyn`)
- [Telegram Desktop](https://github.com/telegramdesktop/tdesktop)
- [Kotatogram](https://github.com/kotatogram/kotatogram-desktop)
- [64Gram](https://github.com/TDesktop-x64/tdesktop)
- [Forkgram](https://github.com/forkgram/tdesktop)

### Libraries & Assets

- [JSON for Modern C++](https://github.com/nlohmann/json)
- [SQLite](https://github.com/sqlite/sqlite)
- [sqlite_orm](https://github.com/fnc12/sqlite_orm)
- [ICU](https://github.com/unicode-org/icu) (bundled regex engine in `Telegram/lib_icu`)
- [androidx sources](https://github.com/androidx/androidx)
- [Solar Icon Set](https://www.figma.com/community/file/1166831539721848736)

## License

Licensed under the **GNU General Public License v3.0 or later** with the OpenSSL linking exception. See [LICENSE](LICENSE) and [LEGAL](LEGAL) for details.
