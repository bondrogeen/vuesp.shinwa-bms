#include "./bms.h"

#include "../const/features.h"
#include "../device/device.h"

namespace {

constexpr uint8_t kPinRx = 5;
constexpr uint8_t kPinTx = 6;

char response[BMS_LEN_RESPONSE];
uint8_t receive = 0;
uint32_t lastRequest = 0;

void sendCommandVersion() {
  // ~120146B00000FDA0
  static const uint8_t cmd[] = {0x7E, 0x31, 0x32, 0x30, 0x31, 0x34, 0x36, 0x42, 0x30, 0x30,
                                0x30, 0x30, 0x30, 0x46, 0x44, 0x41, 0x30, 0x0D};
  Serial1.write(cmd, sizeof(cmd));
}

void sendCommandMain() {
  // ~12014631E00201FD36
  static const uint8_t cmd[] = {0x7E, 0x31, 0x32, 0x30, 0x31, 0x34, 0x36, 0x33, 0x31, 0x45,
                                0x30, 0x30, 0x32, 0x30, 0x31, 0x46, 0x44, 0x33, 0x36, 0x0D};
  Serial1.write(cmd, sizeof(cmd));
}

void sendCommandAlarm() {
  // ~12014633E00201FD34
  static const uint8_t cmd[] = {0x7E, 0x31, 0x32, 0x30, 0x31, 0x34, 0x36, 0x33, 0x33, 0x45,
                                0x30, 0x30, 0x32, 0x30, 0x31, 0x46, 0x44, 0x33, 0x34, 0x0D};
  Serial1.write(cmd, sizeof(cmd));
}

int32_t parseHexValue(char* data, uint16_t start, uint8_t len) {
  if (len == 0 || len > 8) return 0;
  int32_t res = 0;
  for (uint8_t i = 0; i < len; i++) {
    char c = (char)data[start + i];
    res = (res << 4) | (c <= '9' ? c - '0' : (c & 0x0F) + 9);
  }
  if (len < 8 && (res & (1 << (len * 4 - 1)))) {
    res |= ~((1 << (len * 4)) - 1);
  }
  return res;
}

void parseMessageMain(char* message) {
  device.cell1 = parseHexValue(message, 19, 4);
  device.cell2 = parseHexValue(message, 23, 4);
  device.cell3 = parseHexValue(message, 27, 4);
  device.cell4 = parseHexValue(message, 31, 4);
  device.temp1 = parseHexValue(message, 37, 4) - 2730;
  device.temp2 = parseHexValue(message, 41, 4) - 2730;
  device.temp3 = parseHexValue(message, 45, 4) - 2730;
  device.temp4 = parseHexValue(message, 49, 4) - 2730;
  device.current = parseHexValue(message, 53, 8);
  device.voltage = parseHexValue(message, 65, 4);
  device.capacity = parseHexValue(message, 73, 4);
  device.fccRaw = parseHexValue(message, 83, 4);
  device.cycle = parseHexValue(message, 87, 4);
  device.dccRaw = parseHexValue(message, 95, 4);
  device.SOC = parseHexValue(message, 99, 2);
}

void parseMessageAlarm(char* message) {
  device.cellCount = parseHexValue(message, 17, 2);
  device.cellStatus1 = parseHexValue(message, 19, 2);
  device.cellStatus2 = parseHexValue(message, 21, 2);
  device.cellStatus3 = parseHexValue(message, 23, 2);
  device.cellStatus4 = parseHexValue(message, 25, 2);

  device.tempCount = parseHexValue(message, 27, 2);
  device.tempStatus1 = parseHexValue(message, 29, 2);
  device.tempStatus2 = parseHexValue(message, 31, 2);
  device.tempStatus3 = parseHexValue(message, 33, 2);
  device.tempStatus4 = parseHexValue(message, 35, 2);

  device.chgCurrStatus = parseHexValue(message, 37, 2);
  device.totalVoltStatus = parseHexValue(message, 39, 2);
  device.dsgCurrStatus = parseHexValue(message, 41, 2);

  device.status1 = parseHexValue(message, 43, 2);
  device.status2 = parseHexValue(message, 45, 2);
  device.status3 = parseHexValue(message, 47, 2);
  device.status4 = parseHexValue(message, 49, 2);
  device.status5 = parseHexValue(message, 51, 2);
  device.status6 = parseHexValue(message, 53, 2);
  device.status7 = parseHexValue(message, 55, 2);
  device.status8 = parseHexValue(message, 57, 2);
  device.status9 = parseHexValue(message, 59, 2);
}

void parseMessageVersion(char* message) {
  int j = 0;
  for (int i = 0; i < 60; i += 2) {
    char hex[3] = {message[13 + i], message[13 + i + 1], 0};
    device.version[j++] = (char)strtol(hex, nullptr, 16);
  }
  device.version[31] = 0;
}

uint8_t hexToByte(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  return 0;
}

bool checkFrame(char* data, uint16_t len) {
  if (len < 5) return false;
  uint16_t crcPacket = 0;
  for (uint8_t i = 0; i < 4; i++) {
    uint16_t index = len - 5 + i;
    uint8_t digit = hexToByte(data[index]);
    crcPacket = (crcPacket << 4) | digit;
  }
  uint32_t sum = 0;
  for (uint16_t i = 1; i < len - 5; i++) sum += data[i];
  uint16_t crcCalc = (uint16_t)(~(sum % 65536) + 1);
  return crcCalc == crcPacket;
}

bool readResponse(char* message) {
  if (!Serial1.available()) return false;
  uint8_t i = 0;
  bool found = false;
  uint32_t timeout = millis() + 100;

  while (Serial1.available() || millis() < timeout) {
    if (Serial1.available()) {
      uint8_t b = Serial1.read();
      if (b == 0x7E) found = true;
      if (found) {
        message[i++] = (char)b;
        if (i >= BMS_LEN_RESPONSE) break;
      }
      timeout = millis() + 100;
    }
  }

  if (!found || i < 5) return false;
  if (message[i - 1] != 0x0D) return false;
  message[i] = 0;
  return checkFrame(message, i);
}

}  // namespace

void setupBms() {
  Serial1.begin(9600, SERIAL_8N1, kPinRx, kPinTx);
}

void loopBms(uint32_t now) {
  if (readResponse(response)) {
    device.lastTime = 0;
    if (response[9] == 51) parseMessageMain(response);
    if (response[9] == 68) parseMessageAlarm(response);
    if (response[9] == 49) parseMessageVersion(response);
    onSendDevice();
  }

  if (now - lastRequest > 2000) {
    lastRequest = now;
    device.lastTime = now;
    if (receive == 0) {
      sendCommandVersion();
    } else if (receive == 1) {
      sendCommandMain();
    } else {
      sendCommandAlarm();
      device.status3 = 0;
      receive = 0;
    }
    receive++;
  }
}
