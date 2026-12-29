#
# SPDX-FileCopyrightText: <text>Copyright 2023-2026 Arm Limited and/or its
# affiliates <open-source-office@arm.com></text>
#
# SPDX-License-Identifier: MIT

require recipes-core/images/aas-image.bb
require recipes-core/images/include/nexios-apollo-ufs.inc
require recipes-core/images/include/nexios-apollo-qboxboot.inc

SUMMARY = "Auto AD Nexios image"

inherit extrausers
CONFLICT_DISTRO_FEATURES = "xen"

# Keep the development accounts used by existing Apollo images.
IMAGE_INSTALL:append = " sudo perf"
EXTRA_USERS_PARAMS:append = " groupadd sudo; useradd -p '' user; useradd -p '' -G sudo ewaol;"
IMAGE_INSTALL:append:apollo-qvp = "${@' panthor-control qvp-opencl tmex-compute' if d.getVar('APOLLO_QVP_GPU_CONTROL') == '1' and d.getVar('APOLLO_QVP_GPU_NATIVE') != '1' else ''}"
