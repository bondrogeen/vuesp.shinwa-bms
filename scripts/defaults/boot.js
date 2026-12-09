// Auto-start: log the firmware and battery snapshot.
log('boot', $info.firmware);
log('bms', $device.voltage, $device.current, $device.SOC);
