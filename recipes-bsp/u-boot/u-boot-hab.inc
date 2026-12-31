inherit imx-hab

# Need this for the create_fuse_cmds.sh script
DEPENDS += "imx-fuses-native"

# Need this for the xxd utility used to sign the i.MX6/i.MX7 bootloader
DEPENDS += "xxd-native"

# Need this to create deterministic CSF binaries when running the NXP Code Signing Tool
DEPENDS += "libfaketime-native"

# build CST binary from sources
DEPENDS += "${@ 'imx-code-signing-tool-native' if d.getVar('TDX_IMX_HAB_CST_BUILD_FROM_SOURCE') == '1' else '' }"

SRC_URI:append = "\
    file://u-boot-hab.cfg \
"

TDX_IMX6_IMX7_CSF_ARTIFACTS = "\
    file://imx6_imx7_create_csf.sh \
    file://imx6_template.csf \
    file://imx6ull_template.csf \
    file://imx7_template.csf \
"
SRC_URI:append:mx6-generic-bsp = "${TDX_IMX6_IMX7_CSF_ARTIFACTS}"
SRC_URI:append:mx7-generic-bsp = "${TDX_IMX6_IMX7_CSF_ARTIFACTS}"

TDX_IMX8M_CST_ARTIFACTS = "\
    file://0001-binman-add-CST-backend-selection-for-i.MX8M-signing.patch \
    file://0002-binman-nxp_imx8mcst-allow-selecting-the-SRK-table-in.patch \
    file://0003-binman-nxp_imx8mcst-allow-enabling-fast-authenticati.patch \
    file://0004-binman-nxp_imx8mcst-support-PKCS-11-URIs-with-percen.patch \
    file://0005-board-toradex-verdin-imx8mm-adjust-U-Boot-proper-off.patch \
    file://imx8m_cst_wrapper.sh \
"
SRC_URI:append:mx8m-generic-bsp = "${TDX_IMX8M_CST_ARTIFACTS}"

TDX_UBOOT_HAB_PATCHES_DOWNSTREAM = "\
    file://0001-bootm-don-t-use-HAB-to-authenticate-FIT-image.patch \
"
SRC_URI:append:apalis-imx8 = "${TDX_UBOOT_HAB_PATCHES_DOWNSTREAM}"
SRC_URI:append:colibri-imx8x = "${TDX_UBOOT_HAB_PATCHES_DOWNSTREAM}"

UBOOT_BINARY_HAB = "${UBOOT_BINARY}"
UBOOT_BINARY_HAB:mx6dl-generic-bsp = "u-boot-ivt.img"
UBOOT_BINARY_HAB:mx6q-generic-bsp = "u-boot-ivt.img"

# Sign U-Boot and generate fuse-cmds.txt again when the PKI changes
do_uboot_assemble_fitimage[file-checksums] += "${@tdx_imx_hab_pki_file_checksums(d)}"
do_compile[file-checksums] += "${@tdx_imx_hab_pki_file_checksums(d) if 'mx8m-generic-bsp' in d.getVar('OVERRIDES').split(':') else ''}"

# Secure debug is enabled only if both tdx-secure-debug class is inherited
# and TDX_SECURE_DEBUG_ENABLE="1"
TDX_SECURE_DEBUG_ENABLE_INTERNAL = "0"
TDX_SECURE_DEBUG_ENABLE_INTERNAL:tdx-secure-debug = "${TDX_SECURE_DEBUG_ENABLE}"

# Make sure fuse-cmds.txt is regenerated if the secure debug authentication key changes
do_uboot_assemble_fitimage[file-checksums] += "${@ d.getVar('TDX_SECURE_DEBUG_KEY_FILE') + ':True' if d.getVar('TDX_SECURE_DEBUG_KEY_FILE') and d.getVar('TDX_SECURE_DEBUG_ENABLE_INTERNAL') == '1' and d.getVar('TDX_SECURE_DEBUG_MODE') == 'authenticated' and d.getVar('TDX_SECURE_DEBUG_SJC_DISABLE') != '1' else ''}"

# Call create_fuse_cmds.sh with all required env vars and parameters
create_fuse_cmds_helper() {
    local soc="$1"

    TDX_IMX_HAB_CST_SRK_FUSE="${TDX_IMX_HAB_CST_SRK_FUSE}" \
    TDX_SECURE_DEBUG_ENABLE="${TDX_SECURE_DEBUG_ENABLE_INTERNAL}" \
    TDX_SECURE_DEBUG_MODE="${TDX_SECURE_DEBUG_MODE}" \
    TDX_SECURE_DEBUG_KEY_FILE="${TDX_SECURE_DEBUG_KEY_FILE}" \
    TDX_SECURE_DEBUG_SJC_HEO="${TDX_SECURE_DEBUG_SJC_HEO}" \
    TDX_SECURE_DEBUG_SJC_DISABLE="${TDX_SECURE_DEBUG_SJC_DISABLE}" \
    TDX_SECURE_DEBUG_FUSE_TEMPLATE="${TDX_SECURE_DEBUG_FUSE_TEMPLATE}" \
    ${STAGING_BINDIR_NATIVE}/create_fuse_cmds.sh \
        "$soc" \
        "${WORKDIR}/fuse-cmds.txt" \
        "${RECIPE_SYSROOT_NATIVE}${datadir}/imx-fuses"
}

python __anonymous() {
    scfgs = (d.getVar('TDX_IMX_HAB_SDP_CONFIGS_INTERNAL') or "").split()
    ucfgs = (d.getVar('UBOOT_CONFIG') or "").split()
    if not ucfgs:
        for _scfg in scfgs:
            if _scfg != "*":
                bb.warnonce(
                    'UBOOT_CONFIG is not in use; TDX_IMX_HAB_SDP_CONFIGS should '
                    'be either empty or set to "*", but it instead contains a '
                    f'configuration named "{_scfg}"; bootloader will not be '
                    'built for SDP loading.')
                break
        return

    for _scfg in scfgs:
        if _scfg == "*":
            continue
        if _scfg not in ucfgs:
            bb.warnonce(
                f'Configuration named "{_scfg}" in TDX_IMX_HAB_SDP_CONFIGS '
                'is not listed in UBOOT_CONFIG and will be ignored; your '
                'bootloader may not be built for SDP loading.')
}

# Sign U-Boot binary and/or SPL (this works both with i.MX6 and i.MX7).
# This is supposed to run in the U-Boot build directory.
imx6_imx7_sign_habv4() {
    local soc="$1"
    local type="$2"
    local binary="$3"

    if [ ! -e "${TDX_IMX_HAB_CST_BIN}" ]; then
        bbfatal "Could not find CST binary at ${TDX_IMX_HAB_CST_BIN}."
    fi

    binary_to_sign="${UBOOT_BINARY_HAB}"
    binary_to_mkcsf="${UBOOT_BINARY_HAB}"

    csf_inc_dcd="0"
    # Run loop in a subshell with set -f to avoid expansion of "*", which
    # variable TDX_IMX_HAB_SDP_CONFIGS (and the internal one) may contain.
    (
	set -f
	for _config in ${TDX_IMX_HAB_SDP_CONFIGS_INTERNAL}; do
            if [ "${_config}" = "${type}" ] || [ "${_config}" = "*" ]; then
		exit 0
            fi
	done
	exit 1
    ) && csf_inc_dcd="1"

    # For SDP loading we need:
    #
    # (a) a CSF determined from a bootloader with a cleared DCD pointer; and
    # (b) a CSF that covers (protects) the DCD blocks.
    #
    if [ "${csf_inc_dcd}" = "1" ]; then
        bbdebug 1 "Generating bootloader binary with cleared DCD pointer (type='${type}')"
        if [ "$(xxd -p -l1 "${binary_to_sign}")" != "d1" ]; then
            bbfatal "File '${binary_to_sign}' does not seem to start with an IVT; aborting."
        fi
        binary_to_mkcsf="${UBOOT_BINARY_HAB}-clrdcd"
        cp -v "${binary_to_sign}" "${binary_to_mkcsf}"
        cp -v "${binary_to_sign}.log" "${binary_to_mkcsf}.log"
        # As per IMX6DRM/IMX7DRM, section titled "Image vector table structure",
        # the 32-bit DCD pointer is at offset 12 (0xC); clear it.
        printf '\0\0\0\0' | dd of="${binary_to_mkcsf}" bs=1 seek=12 conv=notrunc
    else
        bbdebug 1 "DCD pointer clearing has been skipped"
    fi

    bbdebug 1 "Generating CSF from U-Boot binary '${binary_to_mkcsf}' (type='${type}')"
    # Generate CSF file:
    LIBFAKETIME_PATH="${STAGING_LIBDIR_NATIVE}/faketime/libfaketime.so.1" \
    TDX_IMX_HAB_CST_SRK="${TDX_IMX_HAB_CST_SRK}" \
    TDX_IMX_HAB_CST_SRK_CERT="${TDX_IMX_HAB_CST_SRK_CERT}" \
    TDX_IMX_HAB_CST_CSF_CERT="${TDX_IMX_HAB_CST_CSF_CERT}" \
    TDX_IMX_HAB_CST_IMG_CERT="${TDX_IMX_HAB_CST_IMG_CERT}" \
    TDX_IMX_HAB_CST_BIN="${TDX_IMX_HAB_CST_BIN}" \
    TDX_IMX_HAB_CST_ARGS="${TDX_IMX_HAB_CST_ARGS}" \
    TDX_IMX_HAB_CST_HSM="${TDX_SIGNED_HSM}" \
    TDX_IMX_HAB_CST_SRK_CA="${TDX_IMX_HAB_CST_SRK_CA}" \
    TDX_IMX_HAB_CST_SRK_INDEX="${TDX_IMX_HAB_CST_SRK_INDEX}" \
    CSF_INC_DCD="${csf_inc_dcd}" \
    IMXBOOT="${binary_to_mkcsf}" \
    HAB_LOG="${binary_to_mkcsf}.log" \
    ${UNPACKDIR}/imx6_imx7_create_csf.sh -m "${soc}" -c "csf_uboot"

    # Save unsigned image and generate signed version by concatenating with the CSF.
    bbdebug 1 "Concatenating CSF binary to U-Boot binary '${binary_to_sign}'"
    if [ -n "${type}" ]; then
        cp  "${binary_to_sign}" "${UBOOT_BINARYNAME}-${type}.${UBOOT_SUFFIX}-unsigned"
        cat "${binary_to_sign}" "csf_uboot.bin" > "${UBOOT_BINARYNAME}-${type}.${UBOOT_SUFFIX}"
    else
        mv  "${binary_to_sign}" "${UBOOT_BINARY}-unsigned"
        cat "${UBOOT_BINARY}-unsigned" "csf_uboot.bin" > "${UBOOT_BINARY}"
    fi

    # Repeat the process for SPL if SPL was also built.
    if [ -n "${SPL_BINARY}" ]; then
        bbdebug 1 "Generating CSF for the U-Boot SPL"
        LIBFAKETIME_PATH="${STAGING_LIBDIR_NATIVE}/faketime/libfaketime.so.1" \
        TDX_IMX_HAB_CST_SRK="${TDX_IMX_HAB_CST_SRK}" \
        TDX_IMX_HAB_CST_SRK_CERT="${TDX_IMX_HAB_CST_SRK_CERT}" \
        TDX_IMX_HAB_CST_CSF_CERT="${TDX_IMX_HAB_CST_CSF_CERT}" \
        TDX_IMX_HAB_CST_IMG_CERT="${TDX_IMX_HAB_CST_IMG_CERT}" \
        TDX_IMX_HAB_CST_BIN="${TDX_IMX_HAB_CST_BIN}" \
        TDX_IMX_HAB_CST_ARGS="${TDX_IMX_HAB_CST_ARGS}" \
        TDX_IMX_HAB_CST_HSM="${TDX_SIGNED_HSM}" \
        TDX_IMX_HAB_CST_SRK_CA="${TDX_IMX_HAB_CST_SRK_CA}" \
        TDX_IMX_HAB_CST_SRK_INDEX="${TDX_IMX_HAB_CST_SRK_INDEX}" \
        IMXBOOT="${SPL_BINARY}" \
        HAB_LOG="${SPL_BINARY}.log" \
        ${UNPACKDIR}/imx6_imx7_create_csf.sh -m "${soc}" -c "csf_SPL"

        bbdebug 1 "Concatenating CSF binary to the U-Boot SPL"
        # Save unsigned SPL and replace original with signed one:
        mv "${SPL_BINARY}" "${SPL_BINARY}-unsigned"
        cat "${SPL_BINARY}-unsigned" "csf_SPL.bin" > "${SPL_BINARY}"

        # TODO: Regenerate u-boot-with-spl.imx
    fi

    # Create fuse commands
    create_fuse_cmds_helper "${soc}"
}

# On i.MX8M, binman signs the SPL and the FIT while building flash.bin, using
# the nxp_imx8mcst etype. The etype takes the PKI from the environment, and
# runs the "cst" found in BINMAN_TOOLPATHS, which is a wrapper that calls the
# CST binary selected by TDX_IMX_HAB_CST_BIN.
TDX_IMX8M_CST_TOOLPATH = "${WORKDIR}/imx8m-cst-toolpath"
EXTRA_OEMAKE:append:mx8m-generic-bsp = " BINMAN_TOOLPATHS=${TDX_IMX8M_CST_TOOLPATH}"

imx8m_cst_env_export() {
    if [ ! -e "${TDX_IMX_HAB_CST_BIN}" ]; then
        bbfatal "Could not find CST binary at ${TDX_IMX_HAB_CST_BIN}."
    fi

    mkdir -p "${TDX_IMX8M_CST_TOOLPATH}"
    ln -sf "${UNPACKDIR}/imx8m_cst_wrapper.sh" "${TDX_IMX8M_CST_TOOLPATH}/cst"

    if [ "${TDX_SIGNED_HSM}" != "1" ]; then
        srk_cert="$(basename "${TDX_IMX_HAB_CST_SRK_CERT}")"
        case "${srk_cert}" in
            SRK${TDX_IMX_HAB_CST_SRK_INDEX}_*) ;;
            *) bbfatal "${srk_cert} (TDX_IMX_HAB_CST_SRK_CERT) does not match TDX_IMX_HAB_CST_SRK_INDEX = \"${TDX_IMX_HAB_CST_SRK_INDEX}\"." ;;
        esac
        case "${srk_cert}" in
            *_ca_crt.pem) srk_ca="1" ;;
            *) srk_ca="0" ;;
        esac
        if [ "${srk_ca}" != "${TDX_IMX_HAB_CST_SRK_CA}" ]; then
            bbfatal "${srk_cert} (TDX_IMX_HAB_CST_SRK_CERT) does not match TDX_IMX_HAB_CST_SRK_CA = \"${TDX_IMX_HAB_CST_SRK_CA}\"."
        fi
    fi

    export TDX_IMX_HAB_CST_BIN="${TDX_IMX_HAB_CST_BIN}"
    export TDX_IMX_HAB_CST_ARGS="${TDX_IMX_HAB_CST_ARGS}"
    export LIBFAKETIME_PATH="${STAGING_LIBDIR_NATIVE}/faketime/libfaketime.so.1"

    export SRK_TABLE="${TDX_IMX_HAB_CST_SRK}"
    export SRK_INDEX="$(expr ${TDX_IMX_HAB_CST_SRK_INDEX} - 1)"
    if [ "${TDX_IMX_HAB_CST_SRK_CA}" = "1" ]; then
        export FAST_AUTH="0"
        export CSF_KEY="${TDX_IMX_HAB_CST_CSF_CERT}"
        export IMG_KEY="${TDX_IMX_HAB_CST_IMG_CERT}"
    else
        export FAST_AUTH="1"
        export SRK_KEY="${TDX_IMX_HAB_CST_SRK_CERT}"
    fi
    if [ "${TDX_SIGNED_HSM}" = "1" ]; then
        export CST_BACKEND="pkcs11"
    else
        export CST_BACKEND="ssl"
    fi
}

do_compile:prepend:mx8m-generic-bsp() {
    imx8m_cst_env_export
}

# binman runs again when the FIT signature node is added to the DTBs
do_uboot_assemble_fitimage:prepend:mx8m-generic-bsp() {
    imx8m_cst_env_export
}

uboot_assemble_fitimage_helper:append:mx6dl-generic-bsp() {
    type="$1"
    binary="$2"
    imx6_imx7_sign_habv4 "IMX6" "${type}" "${binary}"
}

uboot_assemble_fitimage_helper:append:mx6q-generic-bsp() {
    type="$1"
    binary="$2"
    imx6_imx7_sign_habv4 "IMX6" "${type}" "${binary}"
}

uboot_assemble_fitimage_helper:append:mx6ull-generic-bsp() {
    type="$1"
    binary="$2"
    imx6_imx7_sign_habv4 "IMX6ULL" "${type}" "${binary}"
}

uboot_assemble_fitimage_helper:append:mx7-generic-bsp() {
    type="$1"
    binary="$2"
    imx6_imx7_sign_habv4 "IMX7" "${type}" "${binary}"
}

uboot_assemble_fitimage_helper:append:mx8m-generic-bsp() {
    create_fuse_cmds_helper "IMX8M"
}

do_deploy:append() {
    if [ -e ${WORKDIR}/fuse-cmds.txt ]; then
        install -d ${DEPLOYDIR}
        install -m 0644 ${WORKDIR}/fuse-cmds.txt ${DEPLOYDIR}
        install -m 0644 ${WORKDIR}/imx-config.fuse ${DEPLOYDIR}
    fi
}

# HSM-backed signing configuration
require ${@oe.utils.conditional('TDX_SIGNED_HSM', '1', 'u-boot-hab-hsm.inc', '', d)}

# HAB/AHAB status command configuration
require u-boot-hab-status.inc
