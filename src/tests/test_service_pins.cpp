#include <stdio.h>
#include <string.h>

#include "../gpio/servicePins.h"

static int failures = 0;

static void expect(bool condition, const char* message) {
  if (!condition) {
    printf("FAIL: %s\n", message);
    failures++;
  }
}

static Port makePort(uint8_t gpio) {
  Port port = {};
  port.key = KEY_PORT;
  port.gpio = gpio;
  port.mode = PORT_INPUT;
  return port;
}

static Port makeService(uint8_t gpio, uint8_t role, uint8_t channel, uint8_t owner) {
  Port port = makePort(gpio);
  port.role = role;
  port.channel = channel;
  port.owner = owner;
  servicePinNormalize(port);
  return port;
}

static Port makeFixed(uint8_t gpio) {
  Port port = {};
  port.key = KEY_PORT;
  port.gpio = gpio;
  port.mode = PORT_NONE;
  port.disabled = 1;
  port.list = 0;
  port.role = PORT_ROLE_GPIO;
  port.channel = 0;
  port.owner = PORT_OWNER_FREE;
  return port;
}

static void testGpioOnly() {
  const BoardInfo* esp32 = boardMapGet(BOARD_MAP_ESP32);
  Port ports[] = {makePort(12), makePort(13), makePort(14)};
  expect(servicePinsValidate(ports, 3, esp32), "gpio-only ports valid");
}

static void testFixedPins() {
  const BoardInfo* esp8266 = boardMapGet(BOARD_MAP_ESP8266);
  const BoardInfo* esp32 = boardMapGet(BOARD_MAP_ESP32);
  const BoardInfo* c3 = boardMapGet(BOARD_MAP_ESP32_C3);
  const BoardInfo* s3 = boardMapGet(BOARD_MAP_ESP32_S3);

  expect(servicePinsPinIsFixed(esp8266, 1), "esp8266 gpio1 fixed");
  expect(servicePinsPinIsFixed(esp8266, 3), "esp8266 gpio3 fixed");
  expect(servicePinsPinIsFixed(esp8266, 16), "esp8266 gpio16 fixed");
  expect(servicePinsPinIsFixed(esp32, 1) && servicePinsPinIsFixed(esp32, 3),
         "esp32 uart0 pins fixed");
  expect(servicePinsPinIsFixed(c3, 18) && servicePinsPinIsFixed(c3, 19) &&
             servicePinsPinIsFixed(c3, 20) && servicePinsPinIsFixed(c3, 21),
         "c3 usb and uart0 pins fixed");
  expect(servicePinsPinIsFixed(s3, 19) && servicePinsPinIsFixed(s3, 20) &&
             servicePinsPinIsFixed(s3, 43) && servicePinsPinIsFixed(s3, 44),
         "s3 usb and uart0 pins fixed");
  expect(!servicePinsPinIsFixed(esp32, 16), "regular pin not fixed");
  expect(!servicePinsPinIsFixed(s3, 18), "s3 gpio18 not fixed");

  Port fixedEsp[] = {makeFixed(1), makeFixed(3), makeFixed(16)};
  expect(servicePinsValidate(fixedEsp, 3, esp8266), "esp8266 fixed ports valid");
  expect(!servicePinIsService(fixedEsp[0]), "fixed pin is not a service role");
  Port fixedC3[] = {makeFixed(18), makeFixed(19), makeFixed(20), makeFixed(21)};
  expect(servicePinsValidate(fixedC3, 4, c3), "c3 fixed ports valid");
  Port fixedS3[] = {makeFixed(19), makeFixed(20), makeFixed(43), makeFixed(44)};
  expect(servicePinsValidate(fixedS3, 4, s3), "s3 fixed ports valid");
  Port fixedMixed[] = {makePort(12), makeFixed(1), makeFixed(3)};
  expect(servicePinsValidate(fixedMixed, 3, esp32), "fixed ports mix with gpio");

  Port changedMode = makeFixed(1);
  changedMode.mode = PORT_INPUT;
  expect(!servicePinsValidate(&changedMode, 1, esp32), "fixed pin mode change rejected");
  Port changedDisabled = makeFixed(1);
  changedDisabled.disabled = 0;
  expect(!servicePinsValidate(&changedDisabled, 1, esp32), "fixed pin enabled rejected");
  Port changedRole = makeFixed(1);
  changedRole.role = PORT_ROLE_UART_RX;
  changedRole.channel = 1;
  expect(!servicePinsValidate(&changedRole, 1, esp32), "fixed pin role change rejected");
  Port changedOwner = makeFixed(1);
  changedOwner.owner = PORT_OWNER_USB_BRIDGE;
  changedOwner.channel = 1;
  expect(!servicePinsValidate(&changedOwner, 1, esp32), "fixed pin owner change rejected");
  Port changedChannel = makeFixed(1);
  changedChannel.channel = 1;
  expect(!servicePinsValidate(&changedChannel, 1, esp32), "fixed pin channel change rejected");
  Port changedList = makeFixed(1);
  changedList.list = 1;
  expect(!servicePinsValidate(&changedList, 1, esp32), "fixed pin list change rejected");
}

static void testFixedBoardI2c() {
  BoardInfo board = *boardMapGet(BOARD_MAP_ESP32);
  const BoardPin pins[] = {
      {4,
       (uint16_t)(BOARD_CAP_INPUT | BOARD_CAP_OUTPUT | BOARD_CAP_BIDIRECTIONAL |
                  BOARD_CAP_I2C_SDA),
       true, "board-i2c", ""},
      {15,
       (uint16_t)(BOARD_CAP_INPUT | BOARD_CAP_OUTPUT | BOARD_CAP_BIDIRECTIONAL |
                  BOARD_CAP_I2C_SCL),
       true, "board-i2c", ""},
  };
  board.pins = pins;
  board.pinCount = 2;
  board.i2cSupported = true;

  expect(servicePinsPinIsFixedI2c(&board, 4), "fixed i2c sda pin detected");
  expect(servicePinsPinIsFixedI2c(&board, 15), "fixed i2c scl pin detected");
  expect(servicePinsPinSupportsRole(&board, 4, PORT_ROLE_I2C_SDA),
         "fixed i2c sda supports sda role");
  expect(servicePinsPinSupportsRole(&board, 15, PORT_ROLE_I2C_SCL),
         "fixed i2c scl supports scl role");
  expect(!servicePinsPinSupportsRole(&board, 4, PORT_ROLE_I2C_SCL),
         "fixed i2c sda rejects scl role");
  expect(!servicePinsPinSupportsRole(&board, 15, PORT_ROLE_I2C_SDA),
         "fixed i2c scl rejects sda role");
  expect(!servicePinsPinSupportsRole(&board, 4, PORT_ROLE_GPIO),
         "fixed i2c pin rejects gpio role");

  {
    Port ports[] = {makeService(4, PORT_ROLE_I2C_SDA, 0, PORT_OWNER_I2C),
                    makeService(15, PORT_ROLE_I2C_SCL, 0, PORT_OWNER_I2C)};
    uint8_t sda = 0;
    uint8_t scl = 0;
    expect(servicePinsValidate(ports, 2, &board), "fixed i2c pair valid");
    expect(servicePinsFindI2c(ports, 2, &board, sda, scl), "fixed i2c pair found");
    expect(sda == 4 && scl == 15, "fixed i2c pins resolved");
  }
  {
    Port ports[] = {
        makeService(4, PORT_ROLE_GPIO, 0, PORT_OWNER_FREE),
        makeService(15, PORT_ROLE_I2C_SCL, 0, PORT_OWNER_I2C),
    };
    expect(!servicePinsValidate(ports, 2, &board),
           "fixed i2c gpio role rejected");
  }
  {
    Port ports[] = {makeService(4, PORT_ROLE_I2C_SDA, 0, PORT_OWNER_I2C),
                    makeService(15, PORT_ROLE_I2C_SCL, 0, PORT_OWNER_I2C)};
    ports[0].mode = PORT_INPUT;
    expect(!servicePinsValidate(ports, 2, &board),
           "fixed i2c mode change rejected");
  }
  {
    Port ports[] = {makeService(4, PORT_ROLE_I2C_SDA, 0, PORT_OWNER_FREE),
                    makeService(15, PORT_ROLE_I2C_SCL, 0, PORT_OWNER_I2C)};
    expect(!servicePinsValidate(ports, 2, &board),
           "fixed i2c owner change rejected");
  }
  {
    Port ports[] = {makeService(4, PORT_ROLE_I2C_SDA, 0, PORT_OWNER_I2C),
                    makeService(15, PORT_ROLE_I2C_SCL, 0, PORT_OWNER_I2C)};
    ports[0].channel = 1;
    expect(!servicePinsValidate(ports, 2, &board),
           "fixed i2c channel change rejected");
  }
  {
    Port ports[] = {makeService(4, PORT_ROLE_I2C_SDA, 0, PORT_OWNER_I2C),
                    makeService(15, PORT_ROLE_I2C_SCL, 0, PORT_OWNER_I2C)};
    ports[0].list = 1;
    expect(!servicePinsValidate(ports, 2, &board),
           "fixed i2c list change rejected");
  }
  {
    Port ports[] = {makeService(4, PORT_ROLE_I2C_SDA, 0, PORT_OWNER_I2C),
                    makeService(15, PORT_ROLE_I2C_SCL, 0, PORT_OWNER_I2C)};
    ports[0].disabled = 0;
    expect(!servicePinsValidate(ports, 2, &board),
           "fixed i2c enabled rejected");
  }
}

static void testI2c() {
  const BoardInfo* esp32 = boardMapGet(BOARD_MAP_ESP32);
  {
    Port ports[] = {makeService(21, PORT_ROLE_I2C_SDA, 0, PORT_OWNER_I2C),
                    makeService(22, PORT_ROLE_I2C_SCL, 0, PORT_OWNER_I2C)};
    uint8_t sda = 0;
    uint8_t scl = 0;
    expect(servicePinsValidate(ports, 2, esp32), "i2c pair valid");
    expect(servicePinsFindI2c(ports, 2, esp32, sda, scl), "i2c pair found");
    expect(sda == 21 && scl == 22, "i2c pins resolved");
  }
  {
    Port ports[] = {makeService(21, PORT_ROLE_I2C_SDA, 0, PORT_OWNER_I2C)};
    expect(!servicePinsValidate(ports, 1, esp32), "i2c sda without scl rejected");
  }
  {
    Port ports[] = {makeService(34, PORT_ROLE_I2C_SDA, 0, PORT_OWNER_I2C),
                    makeService(22, PORT_ROLE_I2C_SCL, 0, PORT_OWNER_I2C)};
    expect(!servicePinsValidate(ports, 2, esp32), "i2c on input-only pin rejected");
  }
  {
    Port ports[] = {makeService(21, PORT_ROLE_I2C_SDA, 0, PORT_OWNER_SERIAL),
                    makeService(22, PORT_ROLE_I2C_SCL, 0, PORT_OWNER_I2C)};
    expect(!servicePinsValidate(ports, 2, esp32), "i2c wrong owner rejected");
  }
  {
    Port ports[] = {makeService(21, PORT_ROLE_I2C_SDA, 0, PORT_OWNER_I2C),
                    makeService(21, PORT_ROLE_I2C_SCL, 0, PORT_OWNER_I2C)};
    expect(!servicePinsValidate(ports, 2, esp32), "i2c duplicate pin rejected");
  }
}

static void testUartChannels() {
  const BoardInfo* esp32 = boardMapGet(BOARD_MAP_ESP32);
  {
    Port ports[] = {makeService(16, PORT_ROLE_UART_RX, 1, PORT_OWNER_FREE),
                    makeService(17, PORT_ROLE_UART_TX, 1, PORT_OWNER_FREE),
                    makeService(4, PORT_ROLE_UART_DE, 1, PORT_OWNER_FREE)};
    int8_t rx = -1;
    int8_t tx = -1;
    int8_t de = -1;
    expect(servicePinsValidate(ports, 3, esp32), "uart pair+de valid");
    expect(servicePinsFindUartChannel(ports, 3, esp32, 1, rx, tx, de),
           "uart channel found");
    expect(rx == 16 && tx == 17 && de == 4, "uart channel pins resolved");
    expect(!servicePinsFindUartChannel(ports, 3, esp32, 2, rx, tx, de),
           "unassigned uart channel not found");
  }
  {
    Port ports[] = {makeService(16, PORT_ROLE_UART_RX, 1, PORT_OWNER_FREE)};
    expect(!servicePinsValidate(ports, 1, esp32), "uart rx without tx rejected");
  }
  {
    Port ports[] = {makeService(16, PORT_ROLE_UART_RX, 1, PORT_OWNER_FREE),
                    makeService(17, PORT_ROLE_UART_TX, 1, PORT_OWNER_FREE),
                    makeService(18, PORT_ROLE_UART_RX, 2, PORT_OWNER_FREE),
                    makeService(19, PORT_ROLE_UART_TX, 2, PORT_OWNER_FREE),
                    makeService(4, PORT_ROLE_UART_DE, 2, PORT_OWNER_FREE)};
    expect(servicePinsValidate(ports, 5, esp32), "de allowed on any uart channel");
    uint8_t channels[4] = {};
    expect(servicePinsUartChannels(ports, 5, esp32, channels, 4) == 2,
           "two uart channels listed");
    expect(channels[0] == 1 && channels[1] == 2, "uart channels sorted");
    int8_t rx = -1, tx = -1, de = -1;
    expect(servicePinsFindUartChannel(ports, 5, esp32, 2, rx, tx, de),
           "uart channel 2 found");
    expect(rx == 18 && tx == 19 && de == 4, "uart channel 2 pins resolved");
  }
  {
    Port ports[] = {makeService(16, PORT_ROLE_UART_RX, 1, PORT_OWNER_SERIAL),
                    makeService(17, PORT_ROLE_UART_TX, 1, PORT_OWNER_SERIAL)};
    expect(!servicePinsValidate(ports, 2, esp32), "legacy serial owner rejected");
  }
  {
    Port ports[] = {makeService(16, PORT_ROLE_UART_RX, 1, PORT_OWNER_MODBUS),
                    makeService(17, PORT_ROLE_UART_TX, 1, PORT_OWNER_MODBUS)};
    expect(!servicePinsValidate(ports, 2, esp32), "legacy modbus owner rejected");
  }
  {
    Port ports[] = {makeService(16, PORT_ROLE_UART_RX, 0, PORT_OWNER_FREE),
                    makeService(17, PORT_ROLE_UART_TX, 0, PORT_OWNER_FREE)};
    expect(!servicePinsValidate(ports, 2, esp32), "system uart0 rejected");
  }
  {
    Port ports[] = {makeService(6, PORT_ROLE_UART_TX, 1, PORT_OWNER_FREE),
                    makeService(16, PORT_ROLE_UART_RX, 1, PORT_OWNER_FREE)};
    expect(!servicePinsValidate(ports, 2, esp32), "reserved flash pin rejected");
  }
  {
    Port ports[] = {makeService(34, PORT_ROLE_UART_TX, 1, PORT_OWNER_FREE),
                    makeService(16, PORT_ROLE_UART_RX, 1, PORT_OWNER_FREE)};
    expect(!servicePinsValidate(ports, 2, esp32), "input-only tx rejected");
  }
  {
    Port ports[] = {makeService(16, PORT_ROLE_UART_RX, 1, PORT_OWNER_FREE),
                    makeService(17, PORT_ROLE_UART_TX, 1, PORT_OWNER_FREE),
                    makeService(4, PORT_ROLE_UART_DE, 1, PORT_OWNER_FREE),
                    makeService(5, PORT_ROLE_UART_DE, 1, PORT_OWNER_FREE)};
    expect(!servicePinsValidate(ports, 4, esp32), "duplicate de rejected");
  }
  {
    Port ports[] = {makeService(16, PORT_ROLE_UART_RX, 1, PORT_OWNER_FREE),
                    makeService(17, PORT_ROLE_UART_TX, 1, PORT_OWNER_FREE),
                    makeService(18, PORT_ROLE_UART_RX, 1, PORT_OWNER_FREE)};
    expect(!servicePinsValidate(ports, 3, esp32), "duplicate rx on channel rejected");
  }
  {
    Port ports[] = {makeService(16, PORT_ROLE_UART_RX, 1, PORT_OWNER_FREE),
                    makeService(17, PORT_ROLE_UART_TX, 1, PORT_OWNER_FREE),
                    makeService(16, PORT_ROLE_UART_DE, 1, PORT_OWNER_FREE)};
    expect(!servicePinsValidate(ports, 3, esp32), "same pin in two uart roles rejected");
  }
}

static void testBoardLimits() {
  const BoardInfo* c3 = boardMapGet(BOARD_MAP_ESP32_C3);
  {
    Port ports[] = {makeService(0, PORT_ROLE_UART_RX, 1, PORT_OWNER_FREE),
                    makeService(1, PORT_ROLE_UART_TX, 1, PORT_OWNER_FREE)};
    expect(servicePinsValidate(ports, 2, c3), "c3 uart1 valid");
  }
  {
    Port ports[] = {makeService(0, PORT_ROLE_UART_RX, 2, PORT_OWNER_FREE),
                    makeService(1, PORT_ROLE_UART_TX, 2, PORT_OWNER_FREE)};
    expect(!servicePinsValidate(ports, 2, c3), "c3 uart2 rejected");
  }

  const BoardInfo* esp8266 = boardMapGet(BOARD_MAP_ESP8266);
  {
    Port ports[] = {makeService(13, PORT_ROLE_UART_RX, 1, PORT_OWNER_FREE),
                    makeService(15, PORT_ROLE_UART_TX, 1, PORT_OWNER_FREE)};
    expect(!servicePinsValidate(ports, 2, esp8266), "esp8266 uart1 tx-only rejected");
  }
  {
    Port ports[] = {makeService(13, PORT_ROLE_UART_RX, 2, PORT_OWNER_FREE),
                    makeService(15, PORT_ROLE_UART_TX, 2, PORT_OWNER_FREE)};
    expect(!servicePinsValidate(ports, 2, esp8266), "esp8266 uart2 rejected");
  }
}

static void testUsbBridge() {
  const BoardInfo* s3 = boardMapGet(BOARD_MAP_ESP32_S3);
  {
    Port ports[] = {makeService(18, PORT_ROLE_UART_RX, 1, PORT_OWNER_USB_BRIDGE),
                    makeService(17, PORT_ROLE_UART_TX, 1, PORT_OWNER_USB_BRIDGE),
                    makeService(4, PORT_ROLE_GPIO, 1, PORT_OWNER_USB_BRIDGE),
                    makeService(5, PORT_ROLE_GPIO, 1, PORT_OWNER_USB_BRIDGE)};
    expect(servicePinsValidate(ports, 4, s3), "usb bridge pins valid");
    int8_t rx = -1, tx = -1, de = -1;
    expect(!servicePinsFindUartChannel(ports, 4, s3, 1, rx, tx, de),
           "usb bridge channel not shared");
    uint8_t channels[4] = {};
    expect(servicePinsUartChannels(ports, 4, s3, channels, 4) == 0,
           "usb bridge channel not listed");
  }
  {
    Port ports[] = {makeService(4, PORT_ROLE_GPIO, 0, PORT_OWNER_USB_BRIDGE)};
    expect(!servicePinsValidate(ports, 1, s3), "usb bridge control pin needs channel 1");
  }
  {
    Port ports[] = {makeService(18, PORT_ROLE_UART_RX, 1, PORT_OWNER_USB_BRIDGE),
                    makeService(17, PORT_ROLE_UART_TX, 1, PORT_OWNER_USB_BRIDGE),
                    makeService(16, PORT_ROLE_UART_RX, 1, PORT_OWNER_FREE),
                    makeService(15, PORT_ROLE_UART_TX, 1, PORT_OWNER_FREE)};
    expect(!servicePinsValidate(ports, 4, s3), "usb bridge channel conflicts with uart");
  }
  {
    Port ports[] = {makeService(4, PORT_ROLE_GPIO, 1, PORT_OWNER_USB_BRIDGE),
                    makeService(16, PORT_ROLE_UART_RX, 1, PORT_OWNER_FREE),
                    makeService(15, PORT_ROLE_UART_TX, 1, PORT_OWNER_FREE)};
    expect(!servicePinsValidate(ports, 3, s3), "usb bridge gpio conflicts with uart");
  }
}

int main() {
  testGpioOnly();
  testFixedPins();
  testFixedBoardI2c();
  testI2c();
  testUartChannels();
  testBoardLimits();
  testUsbBridge();

  if (failures == 0) {
    printf("All service pin tests passed\n");
    return 0;
  }
  printf("%d service pin test(s) failed\n", failures);
  return 1;
}
