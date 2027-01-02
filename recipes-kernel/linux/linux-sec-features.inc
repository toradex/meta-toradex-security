FILESEXTRAPATHS:prepend := "${THISDIR}/files:"

# dm-verity support
require ${@ 'linux-dm-verity.inc' if 'tdx-signed-dmverity' in d.getVar('OVERRIDES').split(':') else ''}

# dm-crypt support
require ${@ 'linux-dm-crypt.inc' if 'tdx-encrypted' in d.getVar('OVERRIDES').split(':') else ''}

# op-tee support
require ${@ 'linux-optee.inc' if d.getVar('TDX_OPTEE_ENABLE') == '1' else ''}

# FIT image signing using an HSM
require ${@oe.utils.conditional('TDX_SIGNED_HSM', '1', 'linux-signed-hsm.inc', '', d)}

# kernel module signing and lockdown
inherit tdx-kernel-hardening
require ${@oe.utils.conditional('TDX_KERNEL_MODSIGN_ENABLE', '1', 'linux-modsign.inc', '', d)}
require ${@oe.utils.conditional('TDX_KERNEL_LOCKDOWN_ENABLE', '1', 'linux-lockdown.inc', '', d)}
