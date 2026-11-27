#import <Foundation/Foundation.h>
#include "catai/ThermalMonitor.hpp"
namespace catai {
ThermalState native_thermal_state() noexcept {
    @autoreleasepool {
        @try {
            if (@available(macOS 10.10.3, *)) {
                switch ([[NSProcessInfo processInfo] thermalState]) {
                    case NSProcessInfoThermalStateNominal: return ThermalState::Nominal;
                    case NSProcessInfoThermalStateFair: return ThermalState::Fair;
                    case NSProcessInfoThermalStateSerious: return ThermalState::Serious;
                    case NSProcessInfoThermalStateCritical: return ThermalState::Critical;
                    default: return ThermalState::Unknown;
                }
            }
        } @catch (NSException* exception) { (void)exception; }
        return ThermalState::Unknown;
    }
}
}
