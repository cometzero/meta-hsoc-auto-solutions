# SPDX-License-Identifier: MIT

FILESEXTRAPATHS:append:apollo-qvp:apollo-xen := ":${THISDIR}/files"

APOLLO_XEN_SOURCE_REQUIRE ?= ""
APOLLO_XEN_SOURCE_REQUIRE:apollo-qvp:apollo-xen = "xen-apollo-hypervisor.inc"
require ${APOLLO_XEN_SOURCE_REQUIRE}

SRC_URI:append:apollo-qvp:apollo-xen = " file://apollo-qvp-xen.cfg"
