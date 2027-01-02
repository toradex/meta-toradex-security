# Kernel hardening: module signing and lockdown

Two Linux kernel features keep code that isn't part of the image out of the running kernel:

- **Module signing**: the kernel loads only modules signed with a key it trusts. The build signs the modules it installs with the kernel's `modules_install`: the kernel's own, and those of most module recipes (see [Modules the build doesn't sign](#modules-the-build-doesnt-sign)).
- **Lockdown**: the kernel refuses the interfaces that let root change the running kernel, such as `/dev/mem` or unsigned kexec. It runs in "integrity" mode.

They protect the kernel only if the kernel itself can't be replaced, so use them with a verified boot chain, such as the one the `tdx-signed` class sets up. Without one, root can install another kernel and reboot. Both features work with any kernel that this layer extends (`linux-yocto`, `linux-intel` and their variants such as `linux-yocto-rt`, and the Toradex and NXP kernels), with or without the signed classes.

## Enabling

Both features are off by default. Set either variable in an OE configuration file (e.g. `local.conf`):

```
TDX_KERNEL_MODSIGN_ENABLE = "1"
TDX_KERNEL_LOCKDOWN_ENABLE = "1"
```

| Variable | Description | Default value |
| :------- | :---------- | :------------ |
| `TDX_KERNEL_LOCKDOWN_ENABLE` | Enable lockdown in integrity mode. It requires module signing, since without it the kernel loads any module even when locked down. | `0` |
| `TDX_KERNEL_MODSIGN_ENABLE` | Enable module signing. The kernel then refuses unsigned modules and modules signed with another key, even without lockdown. | Same value as `TDX_KERNEL_LOCKDOWN_ENABLE` |

Setting `TDX_KERNEL_LOCKDOWN_ENABLE = "1"` together with `TDX_KERNEL_MODSIGN_ENABLE = "0"` stops the build with an error.

## The module-signing key

The kernel embeds the certificate and trusts modules signed with the matching key. This key belongs to the kernel only: it isn't a UEFI `db` key and must not be enrolled in the firmware.

| Variable | Description | Default value |
| :------- | :---------- | :------------ |
| `TDX_KERNEL_MODSIGN_KEY_DIR` | Directory of the default key and certificate | `${TOPDIR}/keys/modsign` |
| `TDX_KERNEL_MODSIGN_KEY` | Private key, in PEM format | `${TDX_KERNEL_MODSIGN_KEY_DIR}/modsign.key` |
| `TDX_KERNEL_MODSIGN_CERT` | X.509 certificate of the key, in PEM format | `${TDX_KERNEL_MODSIGN_KEY_DIR}/modsign.crt` |
| `TDX_KERNEL_MODSIGN_GENERATE_KEY` | Generate a development key and certificate when they're missing. With `0`, a missing file stops the build. | `1` |

The development key is a 4096-bit RSA key with a self-signed certificate, generated the first time the kernel is built if both files are missing. If only one of them exists, the build stops rather than replace it. For production, provide your own key and certificate and set `TDX_KERNEL_MODSIGN_GENERATE_KEY = "0"`. Only RSA keys are supported: the kernel configuration enables no other key type. HSM-backed signing (`TDX_SIGNED_HSM`) doesn't cover this key yet, so it's always a file.

To create a production key, give it the properties the kernel gives its own key (`certs/default_x509.genkey` in the kernel sources), which the development key has too: an RSA key and a self-signed certificate, both in PEM format, with `CA:FALSE` and the digital-signature key usage. For example:

```
openssl req -new -x509 -nodes -utf8 -sha512 -days 36500 \
    -newkey rsa:4096 -subj "/CN=<your product> kernel module signing key" \
    -addext "basicConstraints=critical,CA:FALSE" \
    -addext "keyUsage=digitalSignature" \
    -addext "subjectKeyIdentifier=hash" \
    -addext "authorityKeyIdentifier=keyid" \
    -keyout modsign.key -out modsign.crt
```

Point `TDX_KERNEL_MODSIGN_KEY` and `TDX_KERNEL_MODSIGN_CERT` at the two files. The kernel's [module signing documentation](https://docs.kernel.org/admin-guide/module-signing.html) describes how the key is used and how modules are signed and checked.

The key stays on the build machine: it isn't deployed or packaged. The build does copy it, with the certificate, into the kernel's build directory and its shared work directory under `TMPDIR`, so whoever can read `TMPDIR` can read the key.

Changing the key or certificate rebuilds the kernel and every out-of-tree module on the next build. The build right after the one that generated the development key does that once too. What counts is the files' content, not their path, so build directories with the same key share sstate. Until the development key exists, the kernel and its modules aren't taken from sstate, since none of it can hold a key the build has yet to generate.

## What lockdown blocks

In integrity mode the kernel refuses, among others:

- `/dev/mem` and `/dev/port`
- kexec of unsigned kernels, and hibernation
- PCI configuration writes and BAR mappings through sysfs and `/proc`
- I/O port access (`iopl`, `ioperm`) and MSR writes on x86
- changes to ACPI tables
- serial port reconfiguration through `TIOCSSERIAL`
- unsafe module parameters
- debugfs files other than plain world-readable ones
- BPF writes to user memory, and kgdb writes to kernel memory

Applications that need any of these can't run with lockdown. Module signing alone doesn't block them.

## Modules the build doesn't sign

The kernel signs a module when it's installed with the kernel's `modules_install`. The kernel's own modules are installed that way, and so are those of recipes that inherit `module` and keep its `do_install`. A recipe that replaces `do_install` and copies its `.ko` files itself ships them unsigned, and the kernel refuses them. Such a recipe has to install them with `modules_install`, or sign them with `sign-file`.

Modules built outside the build, for example with an SDK, aren't signed either. They have to be signed with the same key, using the kernel's `sign-file`. It's built into the kernel's shared work directory, `tmp/work-shared/<MACHINE>/kernel-build-artifacts`, by `make-mod-scripts`, which runs only when an out-of-tree module recipe is built. Build it in the same build as the image, then sign:

```
bitbake make-mod-scripts
tmp/work-shared/<MACHINE>/kernel-build-artifacts/scripts/sign-file sha512 modsign.key modsign.crt module.ko
```

The signature is appended to `module.ko`.
