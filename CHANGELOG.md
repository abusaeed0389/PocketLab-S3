# Changelog

## Unreleased

- Fixed the APK build: a compile error in BleLink.java (lambda reading a final field before the constructor set it).
- Workflow actions moved to Node 24 releases.
- About page lists only the portfolio and the PocketLab S3 repository.
- Workflow: added validation, firmware metadata and checksums, download links, least-privilege permissions.
- Pinned the ESP32 platform and IRremote versions.
- Website redesigned on one set of design tokens (see docs/design.md): header, side and mobile navigation, footer, buttons, forms, tables, documentation and simulator.
- Fixed: the UART monitor did not show incoming data, and the flash page did not load its installer (element ids were parsed wrongly).
- Changing language now keeps the reading position.
- Logo and Android icon use the #EA580C orange.

## 2.0.0
- Real BLE scanning and a Wi-Fi scan with BSSID and security type.
- USB and BLE control protocol with PIN.
- New orange and white website in English and Bangla, with separate phone and desktop layouts.
- Android app and APK build; website hosted on Vercel; GitHub Pages removed.
- Fixed ghost images in the 3D view on some phones (opaque canvas, clipped stage, draw on change).
- Simulator no longer shows made-up radio or sensor data.

## 1.1.0
- Fixed a firmware compile error in the boot chime (`::tone`).
- Simulator now shows the current premium case, with a working Back key.
- Website moved to `index.html` at the repository root.
- One workflow for unzip, firmware build and GitHub Pages.
- Removed duplicate STL and ZIP copies.
