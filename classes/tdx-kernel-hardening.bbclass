# Kernel module signing and lockdown, for any kernel that requires
# linux-sec-features.inc. Independent of the signing classes; see
# docs/README-kernel-hardening.md.

TDX_KERNEL_LOCKDOWN_ENABLE ?= "0"
# Lockdown checks modules only through module signing, so it brings it along
TDX_KERNEL_MODSIGN_ENABLE ?= "${TDX_KERNEL_LOCKDOWN_ENABLE}"

# Module-signing key and certificate, in PEM; the key is the kernel's own,
# not a UEFI db key. Development ones are generated when missing.
TDX_KERNEL_MODSIGN_KEY_DIR ?= "${TOPDIR}/keys/modsign"
TDX_KERNEL_MODSIGN_KEY ?= "${TDX_KERNEL_MODSIGN_KEY_DIR}/modsign.key"
TDX_KERNEL_MODSIGN_CERT ?= "${TDX_KERNEL_MODSIGN_KEY_DIR}/modsign.crt"
TDX_KERNEL_MODSIGN_GENERATE_KEY ?= "1"

python __anonymous() {
    for var in ("TDX_KERNEL_MODSIGN_ENABLE", "TDX_KERNEL_LOCKDOWN_ENABLE",
                "TDX_KERNEL_MODSIGN_GENERATE_KEY"):
        if d.getVar(var) not in ("0", "1"):
            bb.fatal('%s must be "0" or "1"' % var)
    if (d.getVar("TDX_KERNEL_LOCKDOWN_ENABLE") == "1" and
            d.getVar("TDX_KERNEL_MODSIGN_ENABLE") != "1"):
        bb.fatal('TDX_KERNEL_LOCKDOWN_ENABLE = "1" needs TDX_KERNEL_MODSIGN_ENABLE = "1": '
                 'without module signing, the locked-down kernel loads any module')
}

def tdx_kernel_modsign_file_checksums(d):
    files = (d.getVar("TDX_KERNEL_MODSIGN_KEY"), d.getVar("TDX_KERNEL_MODSIGN_CERT"))
    return " ".join("%s:%s" % (f, os.path.exists(f)) for f in files)

# Generates the development key pair when both files are missing, then puts
# key and certificate where CONFIG_MODULE_SIG_KEY names them.
tdx_kernel_modsign_prepare_key() {
    key="${TDX_KERNEL_MODSIGN_KEY}"
    crt="${TDX_KERNEL_MODSIGN_CERT}"
    if [ ! -f "$key" ] || [ ! -f "$crt" ]; then
        if [ "${TDX_KERNEL_MODSIGN_GENERATE_KEY}" != "1" ]; then
            bbfatal "Module-signing key or certificate missing: $key, $crt"
        fi
        mkdir -p "$(dirname "$key")" "$(dirname "$crt")"
        # Decided under the lock, so a pair being generated never looks like half a pair
        (
            flock 9
            if [ ! -f "$key" ] && [ ! -f "$crt" ]; then
                bbnote "Generating the development module-signing key $key"
                umask 077
                # The extensions of the kernel's own certs/default_x509.genkey
                openssl req -new -x509 -nodes -utf8 -sha512 -days 36500 \
                    -newkey rsa:4096 -subj "/CN=Development kernel module signing key" \
                    -addext "basicConstraints=critical,CA:FALSE" \
                    -addext "keyUsage=digitalSignature" \
                    -addext "subjectKeyIdentifier=hash" \
                    -addext "authorityKeyIdentifier=keyid" \
                    -keyout "$key.tmp" -out "$crt.tmp"
                chmod 644 "$crt.tmp"
                mv "$crt.tmp" "$crt"
                mv "$key.tmp" "$key"
            elif [ ! -f "$key" ] || [ ! -f "$crt" ]; then
                # Never replace half of a pair: the other half may be a real key
                bbfatal "Only one of the module-signing key and certificate exists: $key, $crt"
            fi
        ) 9>"$(dirname "$key")/.modsign.lock"
    fi
    install -d "${B}/certs"
    rm -f "${B}/certs/tdx-modsign.pem"
    # The newline keeps the two apart when the key file lacks a final one
    (umask 077; { cat "$key"; echo; cat "$crt"; } > "${B}/certs/tdx-modsign.pem")
}
# The key's content is in do_configure's file checksums; its path would only
# tie the kernel's task hashes to the build directory
tdx_kernel_modsign_prepare_key[vardepsexclude] += "TDX_KERNEL_MODSIGN_KEY TDX_KERNEL_MODSIGN_CERT"
