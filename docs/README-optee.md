# OP-TEE

A Trusted Execution Environment (TEE) is an environment where the code executed and the data accessed are isolated and protected in terms of confidentiality (no one has access to the data) and integrity (no one can change the code and its behavior).

TEE might be a good solution to store and manage secrets (e.g. encryption keys) and isolate the execution of security-sensitive operations like biometric authentication, digital payments, copyright protection, etc.

[OP-TEE](https://www.trustedfirmware.org/projects/op-tee/) (Open Portable Trusted Execution Environment) is an open-source TEE designed as a companion to a non-secure Linux kernel running on ARM Cortex-A cores using the TrustZone technology.

This layer provides support for running OP-TEE on the following SoMs:

- Apalis iMX6
- Aquila AM69
- Aquila iMX95
- Colibri iMX6
- Colibri iMX7D (1GB eMMC variant only)
- Lino iMX93
- OSM iMX93
- SMARC iMX8MP
- SMARC iMX95
- Verdin AM62
- Verdin AM62P
- Verdin iMX8MP
- Verdin iMX8MM
- Verdin iMX95

## Enabling OP-TEE

To enable OP-TEE on the supported hardware platforms, one needs to globally inherit the `tdx-optee` class by adding the following line to an OE configuration file (e.g. `local.conf`):

```
INHERIT += "tdx-optee"
```

OP-TEE support requires the `meta-arm` layer in `bblayers.conf`.

A few variables can be used to customize the behavior of this feature:

| Variable | Description | Default value |
| :------- | :---------- | :------------ |
| TDX_OPTEE_DEBUG | Enable OP-TEE debug messages to the serial console (`1` to enable or `0` to disable) | `0` |
| TDX_OPTEE_INSTALL_TESTS | Enable the installation of OP-TEE test applications, and build OP-TEE OS with embedded tests (`1` to enable or `0` to disable) | `0` |
| TDX_OPTEE_FS_PARENT_PATH | Defines the root directory when using the REE (Rich Execution Environment) filesystem for storage. It must be used only by OP-TEE, as its owner and permissions are changed at boot | `/data/tee` |
| TDX_OPTEE_FS_RPMB | Enable support for using the eMMC RPMB partition as a secure storage device (`1` to enable or `0` to disable) | `0` |
| TDX_OPTEE_FS_RPMB_DEV_ID | Configure the eMMC RPMB partition device node. For example, if configured with `2`, the TEE supplicant will use `/dev/mmcblk2rpmb` to communicate with to the RPMB partition | `0` |
| TDX_OPTEE_FS_RPMB_MODE | RPMB secure storage operation mode. Valid options are `development` (to be used during development), `factory` (to enroll the RPMB key in a secure provisioning environment) and `production` (to be used in production). For more information on how to configure this variable, see the section [RPMB support in OP-TEE](/docs/README-optee.md#rpmb-support-in-op-tee) | Empty |
| TDX_OPTEE_FTPM | Enable support for a firmware TPM (fTPM) implementation running as trusted application in OP-TEE (`1` to enable or `0` to disable). For more information on how an fTPM works, see the section [fTPM support in OP-TEE](/docs/README-optee.md#ftpm-support-in-op-tee) | `0` |
| TDX_OPTEE_PKCS11 | Enable support for PKCS#11 trusted application (`1` to enable or `0` to disable). For more information on how an PKCS#11 works, see the section [PKCS#11 support in OP-TEE](/docs/README-optee.md#pkcs11-support-in-op-tee) | `0` |

## Testing OP-TEE

OP-TEE can be validated using its test applications, which can be installed in the image by adding the following line to an OE configuration file (e.g. `local.conf`):

```
TDX_OPTEE_INSTALL_TESTS = "1"
```

After building with the test applications, a "hello world" application can be used to test the communication between the Normal World (Linux) and the Secure World (OP-TEE):

```
# optee_example_hello_world
```

There is also a complete test suite that can be used to validate OP-TEE:

```
# xtest
```

Applications that don't run as root need to be in the `tee` group to access the OP-TEE device (`/dev/tee0`).

In case of issues, try enabling debug messages via the `TDX_OPTEE_DEBUG` variable.

## Secure storage for persistent data in OP-TEE

OP-TEE requires a secure storage solution to save persistent data, including cryptographic keys, key materials, and general-purpose data.

There are currently two secure storage implementations in OP-TEE:

- The first one relies on the normal world (REE) file system.
- The second one makes use of the Replay Protected Memory Block (RPMB) partition of an eMMC device.

When relying on the normal world file system, OP-TEE will use `/data/tee/` as its secure storage location in the Linux file system (this directory can be changed via the `TDX_OPTEE_FS_PARENT_PATH` variable). All stored data is encrypted using a Hardware Unique Key (HUK), which is supplied by the CAAM driver or EdgeLock Enclave (ELE) on i.MX platforms and the DMSC subsystem on K3-based devices (e.g., AM6X).

The `tee-supplicant` daemon runs as the `teesuppl` user (except on SysVinit based images for i.MX, where the init script from `meta-freescale` still runs it as root). When using the normal world file system, this layer makes sure that the storage directory exists and belongs to this user before starting the daemon. Files created by older releases, where the daemon ran as root, also have their owner changed.

To be able to write and persist data, OP-TEE needs a read-write filesystem mounted at `/data`. When rootfs signature checking is enabled via the `tdxref-signed` class, the rootfs image will be generated using the `dm-verity` kernel feature, which is read-only. In this case, to provide a read-write filesystem to OP-TEE, the `tdx-tezi-data-partition` class will be automatically inherited. This class will create an additional partition in the eMMC and mount it by default at `/data`. For more information on how this class works, have a look at its documentation ([README-data-partition.md](README-data-partition.md)).

If your rootfs is read-only and you are not using a Toradex Easy Installer image, ensure that the `/data` directory is mounted on a writable partition. Failing to do so will prevent OP-TEE from functioning properly (in case you are relying on the normal world file system for secure storage).

For testing purposes, `TDX_OPTEE_FS_PARENT_PATH` can point to a directory in a tmpfs (e.g. `/run/tee`). In this case, all the objects saved by OP-TEE are lost on reboot.

When using RPMB (Replay Protected Memory Block) as the secure storage device, a writable `/data` partition is not required. The RPMB partition is used instead for secure storage. For more information on RPMB usage with OP-TEE, see the section [RPMB support in OP-TEE](/docs/README-optee.md#rpmb-support-in-op-tee).

For further details on how secure storage works in OP-TEE, refer to the [OP-TEE documentation](https://optee.readthedocs.io/en/latest/architecture/secure_storage.html).

## RPMB support in OP-TEE

RPMB (Replay Protected Memory Block) is a dedicated partition available on some flash-based storage devices (eMMC, UFS, NVMe, etc) that makes it possible to store and retrieve data with integrity and authenticity support. It was introduced in eMMC version 4.4, and it is available and ready to be used on most Toradex modules.

When using the RPMB partition, a symmetric key is used to authenticate reads and writes. In a nutshell, here is how it works:

- An authentication key is first programmed to the storage device. This step must occur in a secure environment, typically in a secure factory setup.
- When writing to the device, the data is hashed and signed with the authentication key, and the storage device will only accept the write operation after checking the signature (this signature is also called message authentication code, or just MAC).
- When reading from the device, the data is returned together with the MAC. The host can also calculate the MAC and compare it with the one received to make sure the message is authentic.

OP-TEE can use the RPMB partition as a secure storage solution instead of relying on the Linux filesystem. To enable this feature, set the `TDX_OPTEE_FS_RPMB` variable to `1`.

One significant challenge with RPMB is the requirement to write a private key to the partition before any operations. This key programming can only be done once and must occur in a secure provisioning environment.

To address this, the `TDX_OPTEE_FS_RPMB_MODE` variable is introduced, allowing you to configure the RPMB operation mode. The supported values are: `development`, `factory`, and `production`. There is no default value, and the build fails if the mode is not set when `TDX_OPTEE_FS_RPMB` is `1`:

- `development`: The RPMB partition is emulated in software by `tee-supplicant`, and the real RPMB partition is not used, even if the Linux kernel is able to access it (`CONFIG_RPMB`). Be aware that the emulation is done in memory, so the contents of the storage is lost after a reboot or when the `tee-supplicant` daemon is restarted. Suitable option for development.
- `factory`: The eMMC RPMB partition is used, and OP-TEE is configured to program the RPMB key, derived from the SoC's Hardware Unique Key (HUK) and other device specific information. This mode is intended for secure factory provisioning environments, and it should never be used outside of a trusted, secure factory setup. Programming the key is irreversible.
- `production`: The eMMC RPMB partition is used with the assumption that the RPMB key has already been programmed (enrolled). Designed for production environments where secure storage relies on a pre-provisioned RPMB key.

With this, one could use an OS image configured in `factory` mode during a secure provisioning process, then deploy an OS image configured in `production` mode to devices in the field. However, be aware that alternative RPMB key provisioning methods exist, and the approach should align with your threat model.

Another important aspect is how the key generation works. Because OP-TEE derives the RPMB authentication key from the SoC's HUK, if the RPMB key is provisioned while the device is in an "open" state (secure boot disabled), it becomes inaccessible once secure boot is enabled, because the HUK changes when the device transitions to a "closed" state.

To prevent this issue, OP-TEE includes a software hook, `plat_rpmb_key_is_ready()`, which platforms can use to enforce a security logic. On i.MX devices based on SNVS/CAAM (i.MX6, i.MX7, i.MX8 and i.MX8M), this hook is implemented in `core/drivers/imx_snvs.c` and prevents the RPMB key from being written unless secure boot is enabled. This behavior can be modified by overriding that function in the OP-TEE OS source code.

This protection is not in place on i.MX9x devices (i.MX93, i.MX95). These SoCs derive the HUK from the EdgeLock Enclave (ELE) rather than SNVS/CAAM, so `core/drivers/imx_snvs.c` is not compiled and `plat_rpmb_key_is_ready()` falls back to OP-TEE's default implementation, which always returns `true`. OP-TEE will therefore allow the RPMB key to be programmed on a device that is still open. Because the RPMB key can only be written once, and the ELE-derived HUK is expected to change when the device is closed, provisioning RPMB before enabling secure boot can leave the RPMB partition permanently unusable. On these modules, always enable secure boot before running `factory` mode provisioning.

More generally, both the HUK derivation and the `plat_rpmb_key_is_ready()` logic are provided by the SoC vendor and can change between OP-TEE releases, BSP versions and security firmware (e.g. ELE) revisions. Since RPMB key programming is a one-time, irreversible operation, always review the implementation shipped in the OP-TEE OS version you are actually building before running `factory` mode provisioning, rather than relying on the behavior described here.

Before deploying a `factory` or `production` configuration, validate it on a sample device. After provisioning, use OP-TEE's test tools to write to the secure storage and check that the RPMB write counter of the eMMC increases. If it does not, secure storage is not using the eMMC RPMB partition. Note that this test does not work in development mode, since the RPMB partition is emulated in memory.

```
# mmc rpmb read-counter /dev/mmcblk*rpmb
# optee_example_secure_storage
# mmc rpmb read-counter /dev/mmcblk*rpmb
```

## fTPM support in OP-TEE

Trusted Platform Modules (TPMs) are designed to enhance system security by performing cryptographic operations such as key generation, encryption, and digital signing. Their primary role is to provide secure storage for cryptographic keys and ensure system integrity by measuring the software environment during the boot process.

An fTPM (Firmware-based Trusted Platform Module) is a type of TPM that operates within firmware, as opposed to being a discrete hardware chip. While it offers similar functionality, it runs inside a Trusted Execution Environment (TEE), such as OP-TEE.

Using this layer, fTPM can be enabled by adding the following line to an OE configuration file (e.g. `local.conf`):

```
TDX_OPTEE_FTPM = "1"
```

fTPM support requires the `meta-tpm` layer (from `meta-security`) in `bblayers.conf`.

When fTPM is enabled, you should have a TPM device at `/dev`:

```
# ls -l /dev/tpm*
```

And the TPM2 tools can be used to test it:

```
# tpm2_getrandom 32 | hexdump -C
```

It's important to note that an fTPM may not entirely replace the need for a discrete TPM chip, as this depends on the specific use case and the product's threat model. Nevertheless, an fTPM can provide adequate security for certain scenarios, especially when incorporating a hardware TPM chip is impractical.

## PKCS#11 support in OP-TEE

PKCS#11 (also known as the Cryptoki API) defines a set of standard calls that allow cryptographic operations (such as signing) to be offloaded to an external module. This module could be a smart card or, in the case of OP-TEE, a software PKCS#11 trusted application, which is presented to the userspace as if it were a hardware module. This trusted application is accessed through a shared object (dynamic library), which acts as the "bridge" that translates cryptographic requests into OP-TEE calls.

Using this layer, the PKCS#11 Trusted Application can be enabled by adding the following line to an OE configuration file (e.g. `local.conf`):

```
TDX_OPTEE_PKCS11 = "1"
```

To verify that the PKCS#11 Trusted Application is enabled and functioning, you can use the `pkcs11-tool` command-line utility:

```
# pkcs11-tool --module /usr/lib/libckteec.so.0 --show-info
Cryptoki version 2.40
Manufacturer     Linaro
Library          OP-TEE PKCS11 Cryptoki library (ver 0.1)
Using slot 0 with a present token (0x0)
```

For additional details on how the PKCS#11 Trusted Application works, refer to the [OP-TEE official documentation](https://optee.readthedocs.io/en/latest/building/userland_integration.html#pkcs-11-driver).

## Limitations

### Colibri iMX6

Currently, OP-TEE cannot be used in conjunction with HAB on Colibri iMX6 due to a limitation in the signing process. A different U-Boot image is generated when OP-TEE is enabled, and the signing scripts need to be adapted to handle it.

### i.MX 8M

On i.MX 8M, OP-TEE secure memory is currently not fully isolated from the normal world. Because the i.MX 8M DDR controller ignores the upper address bits, secure DRAM can also be reached through address aliases that fall through to the TZASC background region 0, which the boot firmware (U-Boot and TF-A) leaves open to the normal world. As a result, a compromised Linux kernel could read OP-TEE secrets such as cryptographic keys or fTPM state.

Exploiting this requires kernel-level code execution, so the practical risk is reduced when secure boot is enabled: a signed boot chain prevents the kernel from being replaced and kernel module signing prevents loading malicious modules, both of which make obtaining kernel-level access harder (though a runtime kernel exploit would still bypass them). Kernel hardening such as `CONFIG_STRICT_DEVMEM` and the device tree `nomap` reservations also limit access to physical memory against user space code.

Fully closing this gap requires coordinated changes in OP-TEE, TF-A and U-Boot (via the the upstream `CFG_TZASC_REGION0_SECURE` option, available in OP-TEE 4.10.0 and newer) and is expected to be resolved once the NXP BSP adopts a newer OP-TEE.

## Important note

This layer provides the foundational infrastructure to enable OP-TEE functionality on supported hardware platforms. However, it is important to note that this layer is not designed to serve as a comprehensive, ready-to-deploy security solution for all use cases. Always make sure to review the implementation and adapt it to your own needs.
