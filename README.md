# OpenEmbedded layer with security-related metadata

This layer contains metadata to enable security features when building a Linux system for Toradex SoMs and other supported hardware platforms. See [MAINTAINERS.md](MAINTAINERS.md) for the maintainers of each platform and the contribution process.

For more information on available Toradex SoMs, please visit:

https://www.toradex.com/computer-on-modules

# Layer dependencies

This layer depends on:

```
URI: git://git.openembedded.org/openembedded-core
layers: meta
branch: scarthgap
revision: HEAD

URI: git://git.openembedded.org/meta-openembedded
layers: meta-oe
branch: scarthgap
revision: HEAD

URI: git://git.yoctoproject.org/meta-security
branch: scarthgap
revision: HEAD
```

# Layer recommendations

This layer recommends:

```
URI: git://git.toradex.com/meta-toradex-nxp.git
branch: scarthgap
revision: HEAD

URI: git://git.toradex.com/meta-toradex-ti.git
branch: scarthgap
revision: HEAD

URI: git://git.yoctoproject.org/meta-security
layers: meta-tpm
branch: scarthgap
revision: HEAD

URI: git://git.yoctoproject.org/meta-arm
layers: meta-arm, meta-arm-toolchain
branch: scarthgap
revision: HEAD
```

The `meta-tpm` layer is required only when using the `tpm` encryption key backend (`TDX_ENC_KEY_BACKEND = "tpm"`) or fTPM support in OP-TEE (`TDX_OPTEE_FTPM = "1"`).

The `meta-arm` layer is required only when using OP-TEE (`tdx-optee`).

# Supported features and SoMs

This layer supports the following security features:

- Secure boot
  - Bootloader signature checking.
  - U-Boot hardening.
  - FIT image signature checking (kernel, DTBs and ramdisk).
  - Rootfs signature checking via `dm-verity`.
- Data-at-rest encryption
  - Encryption key management via the Trusted Keys kernel subsystem
  - Block device encryption with `dm-crypt`
- TEE (Trusted Execution Environment)
  - Support for running OP-TEE
- Secure debug
  - Support for generating the artifacts required to enable authenticated JTAG and other secure debug modes provided by the SoC.
- Kernel hardening
  - Kernel module signing.
  - Kernel lockdown.

For more information on the available features, please check the corresponding documentation:

| Documentation | Description |
| :------------ | :---------- |
| [docs/README-secure-boot.md](docs/README-secure-boot.md) | General documentation about the secure boot feature |
| [docs/README-secure-boot-imx.md](docs/README-secure-boot-imx.md) | Details on the secure boot implementation for NXP iMX based SoMs |
| [docs/README-secure-boot-k3.md](docs/README-secure-boot-k3.md) | Details on the secure boot implementation for TI K3 based SoMs (e.g. AM62) |
| [docs/README-encryption.md](docs/README-encryption.md) | General documentation about the data-at-rest encryption feature |
| [docs/README-optee.md](docs/README-optee.md) | Documentation on how to run a Trusted Execution Environment (OP-TEE) together with the Linux kernel |
| [docs/README-secure-debug.md](docs/README-secure-debug.md) | General documentation about the secure debug feature |
| [docs/README-secure-debug-sjc.md](docs/README-secure-debug-sjc.md) | Details on the secure debug implementation for NXP iMX6, iMX7 and iMX8 based SoMs |
| [docs/README-secure-debug-ele.md](docs/README-secure-debug-ele.md) | Details on the secure debug implementation for NXP iMX9 based SoMs |
| [docs/README-data-partition.md](docs/README-data-partition.md) | Documentation on how to create an additional partition for storing persistent data |
| [docs/README-kernel-hardening.md](docs/README-kernel-hardening.md) | Documentation on kernel module signing and kernel lockdown |

On Toradex SoMs, use this layer with the Toradex Embedded Linux BSP release based on the same Yocto release as this branch.

# License

All metadata is MIT licensed unless otherwise stated. Source code and binaries included in tree for individual recipes are under the LICENSE stated in each recipe (.bb file) unless otherwise stated.

This README document is Copyright (C) 2024 Toradex AG.
