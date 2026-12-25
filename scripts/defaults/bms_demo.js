// Print the BMS snapshot every 10 seconds.
while (1) {
  log('bms', $device.voltage, $device.current, $device.SOC, $device.temp1);
  wait(10000);
}
