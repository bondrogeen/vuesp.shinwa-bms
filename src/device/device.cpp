#include "./device.h"

#include "../config/ConfigStore.h"
#include "../const/features.h"
#include "../tasks/tasks.h"
#include "../utils/log.h"
#if VUESP_SCRIPT
#include "../data/DataSchema.h"
#include "../diag/diag.h"
#include "../files/files.h"
#include "../init/init.h"
#include "../runner/bytecode/BytecodeService.h"
#include "../runner/protocol.h"
#endif

Buffer myBuffer = {KEY_BUFFER};

// Saihang / Anenji BMS state: filled by src/bms/bms.cpp.
Device device = {KEY_DEVICE, 0};
uint32_t lastTimeDevice = 0;
uint32_t lastTimeInfo = 0;

#if VUESP_SCRIPT
#define VARS_SEND_INTERVAL_MS 100

Vars scriptVars = {KEY_VARS, 0};
static Vars scriptVarsSent = {KEY_VARS, 0};
static uint32_t lastVarsSend = 0;

static void onSendVars(uint32_t now) {
  scriptVars.key = KEY_VARS;
  scriptVars.command = 0;
  scriptVarsSent = scriptVars;
  lastVarsSend = now;
  wsSendAll((uint8_t*)&scriptVars, sizeof(scriptVars));
}
#endif

void onWsEventDevice(void* arg, uint8_t* data, size_t len, uint32_t clientId, uint8_t task) {
  AwsFrameInfo* info = (AwsFrameInfo*)arg;
  if (task == KEY_DEVICE && info->len == sizeof(device) && len >= sizeof(device)) {
    memcpy(&device, data, sizeof(device));
  }
#if VUESP_SCRIPT
  if (task == KEY_VARS && data && len > 0) {
    // Only a full frame with CMD.SET writes; a key-only or CMD.GET frame is a
    // read request and must never zero the shared variables.
    if (info->len == sizeof(Vars) && len >= sizeof(Vars) && data[1] == CMD_SET) {
      memcpy(&scriptVars, data, sizeof(Vars));
      scriptVars.key = KEY_VARS;
      scriptVars.command = 0;
    }
  }
#endif
}

void onSendDevice() {
  wsSendAll((uint8_t*)&device, sizeof(device));
}

// only port.interrupt == GPIO_INTERRUPT_CHANGE
void deviceGPIO(Port* port, uint8_t type) {
#if VUESP_LOG_LEVEL >= 2
  VUESP_LOG(2, "gpio:%d, value:%d", port->gpio, port->value);
  if (type == EVENT_LONG_PRESS) {
    VUESP_LOG(2, ", type:long");
  } else if (type == EVENT_REPEAT) {
    VUESP_LOG(2, ", type:repeat");
  } else if (type == EVENT_CLICK) {
    VUESP_LOG(2, ", type:click, count:%d", port->count);
  }
  VUESP_LOGLN(2, "");
#else
  (void)port;
  (void)type;
#endif
}

void setupDevice() {
#if VUESP_SCRIPT
  bytecodeService.addData("device", &device, kDeviceFields, kDeviceFieldCount);
  bytecodeService.addData("info", &infoFS, kInfoFields, kInfoFieldCount);
  bytecodeService.addData("vars", &scriptVars, kVarsFields, kVarsFieldCount);
#endif
}

void setupFirstDevice() {
  const TConfigStatus status =
      configStore.read("device", &device, sizeof(device), CONFIG_DEVICE_VERSION);
  if (status == TConfigStatus::Ok) {
    device.command = 0;
  }
#if VUESP_LOG_LEVEL >= 1
  else if (status != TConfigStatus::NotFound) {
    VUESP_LOG(1, "[config] device read: %d\n", (int)status);
  }
#endif
}

void loopDevice(uint32_t now) {
  // Periodic push is a template: it shows how a user can stream device state.
  if (now - lastTimeDevice > 10000) {
    lastTimeDevice = now;
    onSendDevice();
  }

#if VUESP_SCRIPT
  // Scripts read info directly from RAM, so refresh it even without a UI.
  if (now - lastTimeInfo > 5000) {
    lastTimeInfo = now;
    getInfo(&infoFS);
    diagFillInfo(infoFS);
  }
#endif

  if (tasks[KEY_BUFFER]) {
    wsSendAll((uint8_t*)&myBuffer, sizeof(myBuffer));
    tasks[KEY_BUFFER] = 0;
  };

#if VUESP_SCRIPT
  // GET and SET requests are answered immediately; script writes are pushed
  // when the shared struct changes (throttled so a busy script cannot flood WS).
  if (tasks[KEY_VARS]) {
    tasks[KEY_VARS] = 0;
    if (wsClientCount() > 0) onSendVars(now);
  } else if (wsClientCount() > 0 &&
             memcmp(&scriptVars, &scriptVarsSent, sizeof(Vars)) != 0 &&
             now - lastVarsSend >= VARS_SEND_INTERVAL_MS) {
    onSendVars(now);
  }
#endif

  if (tasks[KEY_DEVICE]) {
    if (device.command == CMD_SAVE) {
      device.command = 0;
      const TConfigStatus status =
          configStore.write("device", &device, sizeof(device), CONFIG_DEVICE_VERSION);
#if VUESP_LOG_LEVEL >= 1
      if (status != TConfigStatus::Ok) {
        VUESP_LOG(1, "[config] device write: %d\n", (int)status);
      }
#endif
    }

    device.command = 0;
    tasks[KEY_DEVICE] = 0;
    onSendDevice();
  };
}
