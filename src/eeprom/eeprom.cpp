#include "./eeprom.h"

void initEEprom() {
  EEPROM.begin(256);
}

bool saveSettings(Settings& settings) {
  EEPROM.put(CONFIG_START, settings);
  return EEPROM.commit();
}

void loadConfig(Settings& settings, uint32_t id) {
  uint16_t version = 0;
  EEPROM.get(CONFIG_START + 4, version);
  if (version == SETTINGS_VERSION || version == SETTINGS_VERSION_LEGACY) {
    EEPROM.get(CONFIG_START, settings);
    // Older builds stored the AP name in the STA SSID, which made AP+STA
    // reconnect to itself. Clear only that exact value.
    char nameDevice[32];
    snprintf(nameDevice, sizeof(nameDevice), "%s%02X", DEF_DEVICE_NAME, id);
    bool changed = false;
    if (strcmp(settings.wifiSsid, nameDevice) == 0) {
      settings.wifiSsid[0] = 0;
      changed = true;
    }
    // Settings layout is unchanged since SETTINGS_VERSION_LEGACY; keep the
    // existing fields and only bump the stored version.
    if (version == SETTINGS_VERSION_LEGACY) {
      settings.version = SETTINGS_VERSION;
      changed = true;
    }
    if (changed) {
      saveSettings(settings);
    }
  } else {
    // Keep the STA SSID empty: the setup AP uses the device name.
    (void)id;
    settings.wifiSsid[0] = 0;
    settings.version = SETTINGS_VERSION;
    saveSettings(settings);
  }
}
