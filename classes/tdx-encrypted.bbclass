# override for conditional assignment
DISTROOVERRIDES .= ":tdx-encrypted"

# Encryption key backend
# This variable defines how the encryption key is managed
# Available options:
#    cleartext -> key is stored in clear text (for testing purposes only!)
#    caam      -> use CAAM (available only on iMX6/7/8 based SoMs)
#    tpm       -> use TPM (Trusted Platform Module)
#    tee       -> use TEE (Trusted Execution Environment)
TDX_ENC_KEY_BACKEND ?= ""
TDX_ENC_KEY_BACKEND:mx6-generic-bsp ?= "caam"
TDX_ENC_KEY_BACKEND:mx7-generic-bsp ?= "caam"
TDX_ENC_KEY_BACKEND:mx8-generic-bsp ?= "caam"

# Encryption cipher preset
# This variable selects the dm-crypt cipher preset (algorithm, key size and IV mode)
# WARNING: changing this on an already-encrypted device will make data unrecoverable
# Available options:
#    aes-xts -> AES-XTS with plain64 IV
#    aes-cbc -> AES-CBC with plain IV
TDX_ENC_CIPHER ?= "aes-xts"

# Encryption key blob location
# This variable defines where the encrypted key will be stored
# Available options:
#    filesystem -> encrypted key blob is stored as a file in the filesystem
#    partition  -> encrypted key blob is stored in a block of the disk outside the dm-crypt partition
TDX_ENC_KEY_LOCATION ?= "filesystem"

# directory to store the encryption key blob
# required if the encryption key location is the filesystem
TDX_ENC_KEY_DIR ?= "/var/local/private/.keys"

# encryption key blob file name
TDX_ENC_KEY_FILE ?= "tdx-enc-key.blob"

# Type of encryption
# This variable defines what will be encrypted
# Available options:
#    partition -> encrypt a full partition
TDX_ENC_STORAGE_TYPE ?= "partition"

# Partition to be encrypted (e.g. /dev/sda1)
TDX_ENC_STORAGE_LOCATION ?= ""

# Number of 512-byte blocks reserved at the end of the partition, outside
# the dm-crypt mapping, where the key blob is stored when the key location
# is the partition. 0 selects the size automatically (1 block with aes-cbc,
# 4 blocks with aes-xts). The value defines the layout of the partition, so
# it must not change once the device is encrypted.
TDX_ENC_STORAGE_RESERVE ?= "0"

# Defines where the encrypted storage will be mounted
TDX_ENC_STORAGE_MOUNTPOINT ?= "/run/encdata"

# Extra arguments passed to "mkfs" when creating the filesystem on top
# of the encrypted storage
TDX_ENC_STORAGE_MKFS_ARGS ?= ""

# Extra arguments passed to "mount" when mounting the encrypted storage
TDX_ENC_STORAGE_MOUNT_ARGS ?= ""

# Enables preservation of existing data on encrypted device
TDX_ENC_PRESERVE_DATA ?= "0"

# Configurable backup RAM use percentage
TDX_ENC_BACKUP_STORAGE_PCT ?= "30"

# tdx-enc-handler provides the scripts to handle encryption
IMAGE_INSTALL:append = " tdx-enc-handler"

# validate encryption parameters
addhandler validate_enc_parameters
validate_enc_parameters[eventmask] = "bb.event.SanityCheck"
python validate_enc_parameters() {
    key_backend = e.data.getVar('TDX_ENC_KEY_BACKEND')
    if key_backend == "":
        bb.fatal("Please set key backend provider via TDX_ENC_KEY_BACKEND.")
    supported_key_backends = ['cleartext','caam','tpm','tee']
    if key_backend not in supported_key_backends:
        bb.fatal("'%s' is invalid. Please set a valid key backend provider via TDX_ENC_KEY_BACKEND." % key_backend)
    if key_backend == "tpm" and 'tpm-layer' not in e.data.getVar('BBFILE_COLLECTIONS').split():
        bb.fatal("The 'tpm' key backend requires the meta-tpm layer (meta-security/meta-tpm). Please add it to bblayers.conf.")

    storage_location = e.data.getVar('TDX_ENC_STORAGE_LOCATION')
    if storage_location == "":
        bb.fatal("Please set storage to be encrypted via TDX_ENC_STORAGE_LOCATION.")

    cipher = e.data.getVar('TDX_ENC_CIPHER')
    supported_ciphers = ['aes-cbc', 'aes-xts']
    if cipher not in supported_ciphers:
        bb.fatal("'%s' is invalid. Please set a valid cipher algorithm via TDX_ENC_CIPHER. Supported: %s" % (cipher, ', '.join(supported_ciphers)))

    # minimum number of reserved blocks needed to store the key blob
    min_reserve = {'aes-cbc': 1, 'aes-xts': 2}
    reserve = int(e.data.getVar('TDX_ENC_STORAGE_RESERVE'))
    if e.data.getVar('TDX_ENC_KEY_LOCATION') == 'partition' and \
            reserve != 0 and reserve < min_reserve[cipher]:
        bb.fatal("TDX_ENC_STORAGE_RESERVE must be 0 (automatic) or at least %d when %s is used "
                 "with TDX_ENC_KEY_LOCATION = \"partition\"." % (min_reserve[cipher], cipher))
}
