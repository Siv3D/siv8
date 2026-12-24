# Siv3D v0.8 (Under Development)
Siv3D v0.8 の開発リポジトリ | Development repository for Siv3D v0.8

## System requirements

| Platform | Development OS | Build tools | App deployment target |
| --- | --- | --- | --- |
| Windows (Intel/AMD x64) | Windows 11 | Visual Studio 2026 with MSVC 14.52+ (`v145`) and Windows SDK | Windows 10 (1709+) or Windows 11 |
| macOS (Apple silicon) | macOS 26.6+ | Xcode 27.0+ with Metal Toolchain | macOS 14.6+ |
| Linux | TBA | TBA | TBA |

The [Windows renderer](docs/renderer2d/README.md#windows-device-requirements)
requires Direct3D feature level 11_0 or higher and the Direct3D 11.1
`ID3D11DeviceContext1` interface with `ConstantBufferOffsetting` support.

## Set up Boost

The Windows and macOS builds require the [Boost 1.90.0](https://www.boost.org/releases/1.90.0/) headers.
Download and extract the source archive, then copy its `boost/` directory into
`Dependencies/boost_1_90_0/` at the repository root. Verify that
`Dependencies/boost_1_90_0/boost/version.hpp` exists. Git ignores the local headers.
Siv3D uses Boost as a header-only dependency on both platforms.

## Windows static libraries

If `Siv3D/lib/Windows/curl/` lacks `libcurl.lib` or `libcurl_d.lib`, follow the
[one-time libcurl build](docs/development/third-party.md#libcurl) before linking
an application. The macOS build uses the system libcurl.

## Documentation

- [アプリ・ゲームを作る | Build an app or game](app-dev/README.md)
- [エンジンを開発する | Develop the engine](docs/README.md)
- [検査・計測・プレビュー | Development tools](tools/README.md)
- [Mesh3D](docs/mesh3d/README.md)
- [Unfinished work](TODO.md)
