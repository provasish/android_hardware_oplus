#
# SPDX-FileCopyrightText: 2026 The LineageOS Project
# SPDX-License-Identifier: Apache-2.0
#
# SELinux policy for OPlus devices on a mainline kernel (no device/qcom/sepolicy_vndr).
#

SYSTEM_EXT_PUBLIC_SEPOLICY_DIRS += \
    hardware/oplus/sepolicy/qti/public

SYSTEM_EXT_PRIVATE_SEPOLICY_DIRS += \
    hardware/oplus/sepolicy/mainline/private

BOARD_VENDOR_SEPOLICY_DIRS += \
    hardware/oplus/sepolicy/mainline/vendor

include device/lineage/sepolicy/libperfmgr/sepolicy.mk
