# SPDX-License-Identifier: MIT

# Only the QVP baremetal product and BSP images use the UFS frontend.
IMAGE_CLASSES:append:apollo-qvp = " image_types_ufs"
IMAGE_FSTYPES:append:apollo-qvp = " ufs"
BOOTLOADER_LINUX_APPEND:append:apollo-qvp = " rootwait"
PACKAGE_INSTALL:append:apollo-qvp = " ufs-utils"
