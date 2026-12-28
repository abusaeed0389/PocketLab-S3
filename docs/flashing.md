# Flashing

**Board:** ESP32-S3-DevKitC-1 **N16R8**. Choose the build for your revision:

| Revision | On-board RGB LED | Back button | Build |
|---|---|---|---|
| v1.1 | GPIO38 | GPIO48 | `hardware` |
| v1.0 | GPIO48 | GPIO38 | `hardware_v10` |

## From the website
1. Computer with Chrome or Edge; USB data cable in the port labelled **UART**.
2. Flash page: pick the revision, tick the board check, continue, confirm.
3. Choose the serial port and allow it. The installer shows progress and the result.
4. If it cannot connect: hold BOOT, tap RESET, release BOOT, retry.
5. Reconnect from the Connect page.

The installer checks the chip family (ESP32-S3), not flash size or board revision.

## With PlatformIO
    cd firmware
    pio run -e hardware -t upload
