#ifndef VUESP_FEATURES_H
#define VUESP_FEATURES_H

#include "../generated/vuespConfig.h"

// Feature flags come from vuesp.config.yaml through the generated header.
// A build flag such as -DVUESP_SCRIPT=0 can still override the generated value.
// This project targets ESP32-C3 only: modules disabled in vuesp.config.yaml
// (modbus, serial, i2c, ethernet, usb) have no sources in the tree.

#endif
