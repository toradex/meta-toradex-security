# Secure boot

Secure boot has the objective of protecting the integrity and authenticity of the operating system components (bootloader, kernel, root filesystem, etc) at boot time.

Secure boot is currently supported on the following SoMs:

- Apalis iMX6
- Apalis iMX8
- Aquila AM69
- Aquila iMX95
- Colibri iMX6DL
- Colibri iMX6ULL (1GB eMMC variant only)
- Colibri iMX7D (1GB eMMC variant only)
- Colibri iMX8X
- Lino iMX93
- OSM iMX93
- SMARC iMX8MP
- SMARC iMX95
- Verdin AM62
- Verdin AM62P
- Verdin iMX8MM
- Verdin iMX8MP
- Verdin iMX95

## Secure boot implementation

The secure boot implementation provided by this layer is based on the verification of digital signatures, where every component of the operating system is signed, and its signature is checked at boot time.

For this, the following features are available (details on the level of support and how to configure might vary depending on the SoM):

- **Bootloader signature checking**: bootloader images are signed at build time and their signature is verified at runtime by the SoC's ROM code.
- **U-Boot hardening**: a few patches are applied to the U-Boot bootloader to make it harder for an attacker to bypass the secure boot process.
- **FIT image signature checking**: a FIT image with the kernel and its artifacts (device trees, ramdisk, etc) is signed at build time and its signature is verified at runtime by the bootloader.
- **Rootfs signature checking**: the rootfs image is generated using the [dm-verity](https://docs.kernel.org/admin-guide/device-mapper/verity.html) kernel feature and its root hash is added to the ramdisk image. The ramdisk will only mount the rootfs if the root hash matches the `dm-verity` image. Since the ramdisk is signed and its signature is checked by the bootloader, this ensures the integrity and authenticity of the rootfs image.

The features actually enabled depend on the class chosen. The options are:

- `tdxref-signed`: all features listed above are enabled (the level of support might vary depending on the SoM, so check the detailed documentation in the following sessions if you need more details).
- `tdx-signed`: all features are enabled except the "Rootfs signature checking". This class may be more suitable than `tdxref-signed` if the rootfs protection via `dm-verity` is not desired (for example, because it's not compatible with the used distro or because the rootfs is protected by other means).

To use the selected class, inherit from it globally by adding the following to an OE configuration file (e.g. your `local.conf`):

```
INHERIT += "<chosen-class>"
```

For example, to enable all features, including rootfs signature checking:

```
INHERIT += "tdxref-signed"
```

The following sessions describe in detail each of these features.

## Bootloader signature checking

The bootloader signature checking implementation is dependent on the System on Chip (SoC).

For details on the bootloader signature checking implementation for SoMs that use NXP iMX-based platforms (i.e. iMX6/7/8/9x), see the [README-secure-boot-imx.md](README-secure-boot-imx.md) file.

For details on the bootloader signature checking implementation for SoMs that use TI K3-based platforms (i.e. AM62/AM69), see the [README-secure-boot-k3.md](README-secure-boot-k3.md) file.

## U-Boot hardening

Toradex is implementing various changes to U-Boot (currently as a series of patches) with the purpose of hardening it for secure boot. The hardening includes the following features:

- **Command whitelisting**: this part of the hardening is responsible for limiting the set of commands available to boot scripts once the device is in closed state - by default, only a small set of commands remain available in that state (mostly those strictly required for booting a secure boot image) alongside a few others considered strictly secure and potentially useful for future boot scripts.
- **Protection against execution of unsigned software by** `bootm`: for securely booting secure boot images the "bootm" command is used in the boot scripts, but this command can also be used insecurely; this part of the hardening tries to ensure only the secure use of the command is possible so that the only possible code path at runtime is that for booting from signed FIT images.
- **CLI access prevention**: this is an extra safeguard whereby the access to the U-Boot CLI gets disabled once the device is in closed state; this is what happens by default (but can be overridden).
- **Kernel command-line protection**: normally U-Boot passes the contents of its environment variable `bootargs` directly to the Linux kernel and this variable in turn has its value set in the persistent U-Boot environment or it is dynamically built by the boot scripts (with Torizon OS following the latter approach) - either way, it is a vector of attack; to prevent tampering of `bootargs` the present protection causes the build to store a copy of the "expected" kernel arguments inside the (signed) FIT image and a related patch to U-Boot to check `bootargs` against that copy at runtime, possibly stopping the boot process in case of a mismatch.

For further details, please refer to the article [Security Hardening of U-Boot](https://developer.toradex.com/torizon/security/u-boot-hardening-for-secure-boot/) at the Toradex website.

The hardening features are controlled by the variables in the following table plus the ones in the next section related to the whitelist:

| Variable | Description | Default value |
| :------- | :---------- | :------------ |
| `TDX_UBOOT_HARDENING_ENABLE` | Enable hardening features as a whole | `1` if both secure boot support (controlled by variable `TDX_IMX_HAB_ENABLE` (NXP) or `TDX_K3_SECBOOT_ENABLE` (TI)) and FIT signing (controlled by `UBOOT_SIGN_ENABLE`) are enabled; `0` otherwise |
| `TDX_UBOOT_HARDENING_ENABLE_DBG` | Enable debugging of the hardening features; among other things this adds a command to U-Boot that allows the hardening and the device state (open/closed in terms of secure boot) to be manually set for testing purposes - **never** do this in production | `0` |
| `TDX_UBOOT_HARDENING_ENABLE_CP_PROT` | Enable the hardening of the "cp" command and allow it to pass the whitelist; this should be enabled only when strictly required by the boot script (standard Toradex boot scripts do not need this) | `0` |
| `TDX_UBOOT_HARDENING_ENABLE_FB_PROT` | Enable the hardening of the Fastboot protocol and allow the "fastboot" command to pass the whitelist; this should be enabled only when building a bootloader for use via Fastboot (such as the one belonging to the Toradex Easy Installer) | `0` |
| `TDX_UBOOT_HARDENING_REQUIRED_BOOTARGS` | Expected value for the fixed part of the kernel command line | Different value for each machine |
| `TDX_UBOOT_HARDENING_AMEND_BOOT_SCRIPT` | When set to `1` the boot script will be amended to make it suitable for secure boot; this only works with the script provided by Toradex for BSP reference images; users employing a custom script should set this to `0` | Same value as variable `TDX_UBOOT_HARDENING_ENABLE` |
| `TDX_UBOOT_HARDENING_AMEND_CONSOLE_ARGUMENT` | Granular control of the boot script amendment: whether or not to amend the console argument; this only works with the script provided by Toradex for BSP reference images | Same value as variable `TDX_UBOOT_HARDENING_AMEND_BOOT_SCRIPT` |
| `TDX_UBOOT_HARDENING_AMEND_ROOT_ARGUMENT` | Granular control of the boot script amendment: whether or not to amend the root argument; this only works with the script provided by Toradex for BSP reference images | Same value as variable `TDX_UBOOT_HARDENING_AMEND_BOOT_SCRIPT` |
| `TDX_UBOOT_HARDENING_CHECK_UNSUPP_BOOTMETH` | Enable a build-time check to determine if an unsupported [bootmeth](https://docs.u-boot.org/en/stable/develop/bootstd/overview.html#bootmeth) is being enabled in U-Boot (which could become an attack vector). | `1` |
| `TDX_UBOOT_HARDENING_DISABLE_UNSUPP_BOOTMETH`| Enable a config fragment in U-Boot to disable unsupported bootmeths; relevant only if the machine is using [Standard Boot](https://docs.u-boot.org/en/stable/develop/bootstd/index.html). | `1` |

### U-Boot hardening / whitelist setup

For fine-tuning the command whitelisting feature the following variables are available:

| Variable | Description | Default value |
| :------- | :---------- | :------------ |
| `TDX_UBOOT_HARDENING_WL_ALLOW_OPEN_CATEG` | Command categories to be allowed when the device is open (as a space-separated list). | `""` |
| `TDX_UBOOT_HARDENING_WL_ALLOW_CLOSED_CATEG` | Command categories to be allowed when the device is closed (as a space-separated list). | `""` |
| `TDX_UBOOT_HARDENING_WL_DENY_OPEN_CATEG`\* | Command categories to be denied when the device is open (as a space-separated list). | `""` |
| `TDX_UBOOT_HARDENING_WL_DENY_CLOSED_CATEG`\* | Command categories to be denied when the device is closed (as a space-separated list). | `""` |
| `TDX_UBOOT_HARDENING_WL_NEEDED_CATEG`\* | Command categories to be allowed regardless of the device open/closed state. | `""` |

When a variable is empty, the default value encoded in U-Boot is utilized. The command categories are currently only available as part of a [patch](../recipes-bsp/u-boot/files/0001-toradex-common-add-command-whitelisting-modules.patch) in header `cmd-categories.h`. The default configuration is kept in the U-Boot control FDT which is part of another [patch](../recipes-bsp/u-boot/files/0002-toradex-dts-add-fragment-file-to-configure-secure-bo.patch) in file `tdx-secboot.dtsi`.

Overall, setting these variables is discouraged (especially the ones with an \*) since they are critical to security. The main use case where some of these variables might be set is when one has a custom boot script requiring commands not present in the Toradex boot scripts. For example, if someone needs to set a GPIO pin in their boot script even when the device is closed they could set (e.g. in their `local.conf` file):

```
TDX_UBOOT_HARDENING_WL_ALLOW_CLOSED_CATEG = "CMD_CAT_ALL_SAFE CMD_CAT_GPIO_CONTROL"
```

### U-Boot hardening / known issues

- On K3 based platforms (Verdin AM62, Aquila AM69), the hardening does not cover the bootloader running on the R5 processor (the boot master); we have plans to evaluate the need for such a protection and implementing it if actually needed.

## Configuring FIT image signing

When the `tdx-signed` or `tdxref-signed` class is inherited, generating and signing a FIT image is enabled by default. Set `UBOOT_SIGN_ENABLE` to `0` to disable it.

This feature uses the default FIT image signing support provided by the `uboot-sign` and `kernel-fit-image` classes from OpenEmbedded Core. See the [Yocto Project documentation](https://docs.yoctoproject.org/ref-manual/classes.html) for more details.

The FIT image is built by a separate recipe, `linux-yocto-fitimage` from OpenEmbedded Core by default, and deployed as `fitImage`. To use your own FIT image recipe, which must inherit `kernel-fit-image`, set `TDX_KERNEL_FIT_RECIPE` to its name and include the layer configuration of the FIT image (OP-TEE nodes, HSM signing) in the recipe or in a bbappend of it:

```
require recipes-kernel/linux/linux-fitimage-sec-features.inc
```

The build fails with an error when the recipe selected by `TDX_KERNEL_FIT_RECIPE` does not include this file.

A few variables can be used to configure this feature, including:

| Variable | Description | Default value |
| :------- | :---------- | :------------ |
| `UBOOT_SIGN_ENABLE` | Enable signing of FIT image | `1` |
| `FIT_GENERATE_KEYS` | Generate the signing keys at build time when they are missing (for development only) | `0` |
| `FIT_SIGN_ALG` | Algorithm used to sign the FIT image, which must match the size of the signing key | `rsa4096` |
| `FIT_SIGN_NUMBITS` | Size in bits of the keys generated when `FIT_GENERATE_KEYS` is `1` | `4096` |
| `UBOOT_SIGN_KEYDIR` | Location of the RSA key and certificate used for signing | `${TOPDIR}/keys/fit` |
| `UBOOT_SIGN_KEYNAME` | The name of the key used for signing configuration nodes | `dev` |
| `UBOOT_SIGN_IMG_KEYNAME` | The name of the key used for signing individual images | `dev2` |
| `TDX_KERNEL_FIT_RECIPE` | The recipe that builds the FIT image | `linux-yocto-fitimage` |

The size of the signing key must match `FIT_SIGN_ALG` (e.g. a 2048-bit key requires `rsa2048`). Otherwise, the U-Boot build fails with `Failed to verify required signature 'key-<name>'`, where `<name>` is the value of `UBOOT_SIGN_KEYNAME`.

The complete list of variables can be found in the `tdx-signed-fit-image.inc` file.

### Configuring FIT image signing / known issues

- On K3 based platforms (Verdin AM62, Aquila AM69), some of the configuration variables (e.g. `FIT_KERNEL_SIGN_KEYNAME`, `FIT_HASH_ALG` (check the complete list in `tdx-signed-fit-image.inc`)) are set through override `k3` to ensure the values coming from layer `meta-toradex-security` override those from layer `meta-ti-bsp`. Due to this, the recommended way to set those variables is via override `forcevariable`. The `UBOOT_SIGN_*` variables can be set normally.

## Configuring rootfs image signing

When the `tdxref-signed` class is inherited, the rootfs image will be generated using the `dm-verity` kernel feature.

The variable `DM_VERITY_IMAGE` must be configured with the name of the image recipe you are building. For example, if you are building an image recipe called `my-custom-image`:

```
DM_VERITY_IMAGE = "my-custom-image"
```

In case you don't want to boot a signed rootfs image, then instead of inheriting `tdxref-signed`, you should inherit `tdx-signed`. When inheriting `tdx-signed` the bootloader and the FIT image will be signed, but the rootfs image signing process with `dm-verity` will be skipped.

## HSM-backed image signing

By default, `meta-toradex-security` performs signing operations using private keys stored as files on the build host filesystem. This is the simplest setup and works well for development, since the signing tools can directly read the key material from the configured paths.

However, this approach also has some drawbacks. Private keys must be present on the machine running the build, which increases the risk of accidental exposure, improper copying, insecure backups, or misuse in shared development and CI environments. It also makes key management more difficult, especially when stronger access control, auditability, or centralized signing infrastructure is required.

To address these limitations, `meta-toradex-security` also supports HSM-backed signing through PKCS#11. With this flow, private key operations are delegated to a PKCS#11-compatible HSM or token instead of using private key files stored on the build host.

For the more information on using an HSM to sign secure boot images, including the list of supported variables and usage examples, refer to [README-secure-boot-hsm.md](README-secure-boot-hsm.md).

## Additional partition for persistent data

When `tdxref-signed` is used to enable secure boot, the rootfs image is generated using the `dm-verity` kernel feature.

Because `dm-verity` is read-only, you might want to create an additional partition in the eMMC to store persistent data.

If that is the case, you can use the `tdx-tezi-data-partition` class. For more information, have a look at its documentation ([README-data-partition.md](README-data-partition.md)).
