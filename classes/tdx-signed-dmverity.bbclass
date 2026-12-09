# add the class name in the overrides for conditional assignment
DISTROOVERRIDES .= ":tdx-signed-dmverity"

# a ramdisk is required to check the root hash of the verity image
INITRAMFS_IMAGE ?= "tdx-reference-ramdisk-image"
INITRAMFS_IMAGE_BUNDLE ?= "0"

# rootfs image that will be used to create dm-verity image
# override it when building a different image recipe
DM_VERITY_IMAGE ?= "tdx-reference-minimal-image"
DM_VERITY_IMAGE_TYPE ?= "ext4"

# enable creation of dm-verity image
IMAGE_CLASSES += "dm-verity-img"

# the dm-verity rootfs is read-only. This is set globally, not only for
# DM_VERITY_IMAGE, because some recipes (e.g. set-hostname) also check it.
IMAGE_FEATURES += "read-only-rootfs"

# we don't need all features from meta-security, so we don't
# include 'security' in DISTROFEATURES. Because of that, a
# warning message is displayed by meta-security. Avoid that by
# setting the variable below.
SKIP_META_SECURITY_SANITY_CHECK = "1"

# Tezi configuration
TEZI_ROOT_SUFFIX = "ext4.verity"
TEZI_ROOT_FSTYPE = "raw"

# Easy Installer needs the size of the rootfs image so it can add to image.json
CONVERSION_DEPENDS_verity:append = " bc-native"
verity_setup:append() {
    SIZE_IN_KB=$(echo "${SIZE}/1024" | bc)
    echo ${SIZE_IN_KB} > ${T}/image-size.${TEZI_ROOT_NAME}
}

# fix cyclic dependency when inheriting image_type_tezi.bbclass
require ${@ 'include/signed/tdx-signed-dmverity-tezi.inc' if 'teziimg' in d.getVar('IMAGE_FSTYPES') else ''}
