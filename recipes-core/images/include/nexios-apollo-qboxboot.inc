# SPDX-License-Identifier: MIT

IMAGE_CLASSES:append:apollo-qvp = " qboxboot"

QBOX_PROVIDER:apollo-qvp = "qbox-apollo-qvp-native"
QBOX_EXE:apollo-qvp = "platforms-vp"
QBOX_CONFIG:apollo-qvp = "platforms/apollo/apollo-qvp-saturn-v.lua"
QBOX_APOLLO_NUM_CPUS:apollo-qvp = "${PC_CPUS_COUNT}"
QBOX_APOLLO_GPU_CONTROL:apollo-qvp = "${APOLLO_QVP_GPU_CONTROL}"
QBOX_ENV_PASSTHROUGH:append:apollo-qvp = " QBOX_APOLLO_NUM_CPUS${@bb.utils.contains('APOLLO_QVP_GPU_CONTROL', '1', ' QBOX_APOLLO_GPU_CONTROL', '', d)}"

QBOX_RSE_PROVISIONING_BUNDLE = "combined_provisioning_message.bin"
QBOX_RSE_PROVISIONING_BUNDLE:apollo-xen = ""

QBOX_IMAGES[kernel] = "${KERNEL_IMAGETYPE}"
QBOX_IMAGES[dtb] = "${APOLLO_QVP_DTB}"
QBOX_IMAGES[rootfs_wic] = "${@d.getVar('IMAGE_LINK_NAME') + '.wic' if 'wic' in (d.getVar('IMAGE_FSTYPES') or '').split() else ''}"
QBOX_IMAGES[ufs_boot0] = "${@d.getVar('IMAGE_LINK_NAME') + '.ufs-boot0.img' if d.getVar('APOLLO_QVP_UFS') == '1' else ''}"
QBOX_IMAGES[ufs_boot1] = "${@d.getVar('IMAGE_LINK_NAME') + '.ufs-boot1.img' if d.getVar('APOLLO_QVP_UFS') == '1' else ''}"
QBOX_IMAGES[ufs_rpmb] = "${@d.getVar('IMAGE_LINK_NAME') + '.ufs-rpmb.img' if d.getVar('APOLLO_QVP_UFS') == '1' else ''}"
QBOX_IMAGES[efi_capsule_disk] = "${@d.getVar('IMAGE_LINK_NAME') + '.ufs-capsule.img' if d.getVar('APOLLO_QVP_UFS') == '1' and d.getVar('UFS_CAPSULE_ENABLED') == '1' else ''}"
QBOX_IMAGES[ap_flash] = "ap-flash-image.img"
QBOX_IMAGES[rse_flash] = "rse-flash-image.img"
QBOX_IMAGES[provisioning_bundle] = "${QBOX_RSE_PROVISIONING_BUNDLE}"
QBOX_IMAGES[rse_otp] = "rse-otp-image.img"
QBOX_IMAGES[rse_rom] = "rse-rom-image.img"
QBOX_IMAGES[si0_ramfw] = "si0_ramfw.bin"
QBOX_IMAGES[si_cl1] = "zephyr-demos-cl1.bin"

# The board's vMCU runs beside QBox, outside the AP root filesystem.
APOLLO_VMCU_DEPENDS = ""
APOLLO_VMCU_DEPENDS:apollo-qvp = "zephyr-vmcu:do_deploy qemu-apollo-native:do_deploy vmcu-silkit-native:do_deploy"
do_build[depends] += "${APOLLO_VMCU_DEPENDS}"
