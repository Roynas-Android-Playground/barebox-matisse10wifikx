# SM-T536 Barebox second-stage port

This tree is the initial second-stage bootloader port for the Samsung Galaxy Tab Advanced 4 (`SM-T536`, `matisse10wifikx`, Exynos 7870).

## Provenance

- Upstream: https://github.com/barebox/barebox.git
- Baseline commit: `23acc2f11182214ff655ed7c3b226160282c6a21`
- Local branch: `matisse10wifikx`
- Existing Exynos second-stage framework: `arch/arm/boards/samsung-exynos/`
- Existing Exynos7870 DTS donors: `j7xelte`, `j6lte`, `j5y17lte`, `a2corelte`, and `on7xelte`

There is no public Exynos7870 LK/lk2nd implementation. The public lk2nd Samsung targets are Qualcomm. Barebox is the existing upstream Samsung/Exynos second-stage implementation and is therefore the port base.

## Initial boot chain

The first target deliberately avoids depending on eMMC or USB support in Barebox:

1. Samsung S-Boot loads `barebox-exynos.img` as the Android boot image kernel.
2. S-Boot passes its downstream DTB in `x0`.
3. Barebox matches the stock model prefix `Samsung MATISSE10 WIFI KOR` and selects its embedded mainline board DTB.
4. S-Boot expands a gzip-wrapped FIT at the Android ramdisk address
   `0x43000000`.
5. Barebox opens that FIT at DRAM offset `0x03000000`, verifies its hashes,
   decompresses the Linux kernel, and supplies the mainline DTB and initramfs.

This allows an initial UART-only second-stage test before storage and fastboot drivers exist.

## Known hardware contract

- DRAM starts at `0x40000000`.
- S-Boot loads the Android kernel payload at `0x40080000`.
- Debug UART is UART2 at `0x13820000`, 115200 8N1.
- Hardware revision 4 selects stock DTBH slot 3, whose downstream model is `Samsung MATISSE10 WIFI KOR rev03 board based on Exynos7870`.
- The final Samsung boot wrapper must preserve all four stock DTBH entries and the `SEANDROIDENFORCE` footer.

## Configuration

```sh
make O=out ARCH=arm64 matisse10wifikx_defconfig
make O=out ARCH=arm64 CROSS_COMPILE=aarch64-linux-gnu- -j$(nproc)
```

The config enables the Samsung Exynos ARM64 machine, inherited-state Samsung
UART support, and FIT boot support. It is derived from `multi_v8_defconfig` and
should be trimmed as additional hardware support is validated.

## Validated milestones

- S-Boot enters `barebox-exynos.img` using the stock four-slot DTBH.
- The low-level UART2 marker appears before relocation.
- Barebox relocates, registers its UART console, and presents the interactive
  menu and shell.
- The default `ramfit` entry opens the mainline Linux/postmarketOS FIT.
- Barebox boots Linux 7.1 with the Matisse DTB and postmarketOS initramfs.
- Linux reaches the postmarketOS UART debug shell.

## Current limitations

- The UART driver intentionally inherits S-Boot's baud, clock, FIFO, and pin
  configuration; native clock/pinctrl setup is not implemented yet.
- Generic DesignWare MCI exists, but Exynos7870 eMMC clock/reset/glue behavior
  and read-only enumeration have not been validated.
- USB gadget/fastboot needs Exynos7870 DWC3/PHY/clock integration.
- eMMC write commands and USB fastboot are not exposed yet.
