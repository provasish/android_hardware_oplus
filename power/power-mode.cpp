/*
 * SPDX-FileCopyrightText: 2024-2025 The LineageOS Project
 * SPDX-License-Identifier: Apache-2.0
 */

#include <aidl/android/hardware/power/BnPower.h>
#include <aidl/vendor/oplus/hardware/charger/ICharger.h>
#include <aidl/vendor/oplus/hardware/touch/IOplusTouch.h>

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/strings.h>
#include <android/binder_manager.h>

#include <OplusTouchConstants.h>

using aidl::android::hardware::power::Mode;
using aidl::vendor::oplus::hardware::charger::ICharger;
using aidl::vendor::oplus::hardware::touch::IOplusTouch;

#ifndef DOUBLE_TAP_INDEP_PATH
#define DOUBLE_TAP_INDEP_PATH "/proc/touchpanel/double_tap_enable_indep"
#endif

#ifdef LIBPERFMGR_EXT
namespace aidl::google::hardware::power::impl::pixel {
#else
namespace aidl::android::hardware::power::impl {
#endif

bool isDeviceSpecificModeSupported(Mode type, bool* _aidl_return) {
    switch (type) {
#ifndef TAP_TO_WAKE_NODE
        case Mode::DOUBLE_TAP_TO_WAKE:
            *_aidl_return = true;
            return true;
#endif
        default:
            return false;
    }
}

bool setDeviceSpecificMode(Mode type, bool enabled) {
    switch (type) {
#ifndef TAP_TO_WAKE_NODE
        case Mode::DOUBLE_TAP_TO_WAKE: {
            std::string tmp;
            int contents = 0;

            const std::string instance = std::string() + IOplusTouch::descriptor + "/default";

            // Mainline kernels have no OplusTouch HAL: write the gesture mask directly.
            if (!AServiceManager_isDeclared(instance.c_str())) {
                LOG(INFO) << "Power mode: " << toString(type) << " isDoubleTapEnabled: " << enabled
                          << " (direct)";
                if (!::android::base::ReadFileToString(DOUBLE_TAP_INDEP_PATH, &tmp)) {
                    PLOG(ERROR) << "Failed to read " << DOUBLE_TAP_INDEP_PATH;
                    return true;
                }
                contents = std::stoi(::android::base::Trim(tmp), nullptr, 16);
                if (enabled) {
                    contents |= OplusTouchConstants::DOUBLE_TAP_GESTURE;
                } else {
                    contents &= ~OplusTouchConstants::DOUBLE_TAP_GESTURE;
                }
                if (!::android::base::WriteStringToFile(std::to_string(contents),
                                                        DOUBLE_TAP_INDEP_PATH, true)) {
                    PLOG(ERROR) << "Failed to write " << DOUBLE_TAP_INDEP_PATH;
                }
                return true;
            }

            std::shared_ptr<IOplusTouch> oplusTouch = IOplusTouch::fromBinder(
                    ndk::SpAIBinder(AServiceManager_waitForService(instance.c_str())));
            LOG(INFO) << "Power mode: " << toString(type) << " isDoubleTapEnabled: " << enabled;

            oplusTouch->touchReadNodeFile(OplusTouchConstants::DEFAULT_TP_IC_ID,
                                          OplusTouchConstants::DOUBLE_TAP_INDEP_NODE, &tmp);
            contents = std::stoi(tmp, nullptr, 16);

            if (enabled) {
                contents |= OplusTouchConstants::DOUBLE_TAP_GESTURE;
            } else {
                contents &= ~OplusTouchConstants::DOUBLE_TAP_GESTURE;
            }

            int aidl_return = 0;
            oplusTouch->touchWriteNodeFile(OplusTouchConstants::DEFAULT_TP_IC_ID,
                                           OplusTouchConstants::DOUBLE_TAP_ENABLE_NODE, "1",
                                           &aidl_return);
            oplusTouch->touchWriteNodeFile(OplusTouchConstants::DEFAULT_TP_IC_ID,
                                           OplusTouchConstants::DOUBLE_TAP_INDEP_NODE,
                                           std::to_string(contents), &aidl_return);
            return true;
        }
#endif
        case Mode::INTERACTIVE: {
            const std::string instance = std::string() + ICharger::descriptor + "/default";
            std::shared_ptr<ICharger> charger = ICharger::fromBinder(
                    ndk::SpAIBinder(AServiceManager_checkService(instance.c_str())));
            if (charger) {
                int aidl_return = 0;
                charger->notifyScreenStatus(enabled, &aidl_return);
            }
            return false;
        }
        default:
            return false;
    }
}

}  // namespace
