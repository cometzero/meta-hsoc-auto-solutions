#
# SPDX-FileCopyrightText: <text>Copyright 2023-2026 Arm Limited and/or its
# affiliates <open-source-office@arm.com></text>
#
# SPDX-License-Identifier: MIT

require recipes-core/images/aas-image.bb

SUMMARY = "Auto AD Nexios image"

inherit extrausers
CONFLICT_DISTRO_FEATURES = "xen"

# Keep the development accounts used by existing Apollo images.
IMAGE_INSTALL:append = " sudo"
EXTRA_USERS_PARAMS:append = " groupadd sudo; useradd -p '' user; useradd -p '' -G sudo ewaol;"
