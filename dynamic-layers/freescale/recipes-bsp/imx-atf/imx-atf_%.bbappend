require ${@'imx-atf-optee.inc' if d.getVar('TDX_OPTEE_ENABLE') == '1' and d.getVar('TDX_OPTEE_ADDR_LOAD') else ''}

# The TF-A Makefile does not track changes in the build options, and the
# meta-freescale revision used by the BSP builds in ${S}/build without
# cleaning it, so a change such as enabling OP-TEE would deploy a bl31 built
# from stale objects. Drop once the BSP's meta-freescale includes commit
# 29475855 on wrynose (a70d4f5 on master, "imx-atf: Build out of tree and
# from a clean directory").
do_compile[cleandirs] += "${S}/build"
