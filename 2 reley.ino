#include "RMaker.h"
#include "WiFi.h"
#include "WiFiProv.h"
#include <AceButton.h>

using namespace ace_button;

const char *service_name = "PROV_12345";
const char *pop = "1234567";

// Имена устройств для приложения
char deviceName_1[] = "Obuvnitsa";
char deviceName_2[] = "Vana";

// Пины
static uint8_t RelayPin1 = 16;
static uint8_t RelayPin2 = 17;
static uint8_t SwitchPin1 = 13;
static uint8_t SwitchPin2 = 12;
static uint8_t wifiLed    = 2;
static uint8_t gpio_reset = 0;

// Переменные состояния (false = LOW = выключено)
bool toggleState_1 = false;
bool toggleState_2 = false;

ButtonConfig config1;
AceButton button1(&config1);
ButtonConfig config2;
AceButton button2(&config2);

void button1Handler(AceButton*, uint8_t, uint8_t);
void button2Handler(AceButton*, uint8_t, uint8_t);

static Switch my_switch1(deviceName_1, &RelayPin1);
static Switch my_switch2(deviceName_2, &RelayPin2);

void write_callback(Device *device, Param *param, const param_val_t val, void *priv_data, write_ctx_t *ctx) {
    const char *device_name = device->getDeviceName();
    const char *param_name = param->getParamName();

    if(strcmp(param_name, "Power") == 0) {
        if(strcmp(device_name, deviceName_1) == 0) {
            toggleState_1 = val.val.b;
            digitalWrite(RelayPin1, toggleState_1 ? HIGH : LOW);
        } else if(strcmp(device_name, deviceName_2) == 0) {
            toggleState_2 = val.val.b;
            digitalWrite(RelayPin2, toggleState_2 ? HIGH : LOW);
        }
        param->updateAndReport(val);
    }
}

void setup() {
    Serial.begin(115200);
    
    // Сначала настраиваем пины на ВЫХОД
    pinMode(RelayPin1, OUTPUT);
    pinMode(RelayPin2, OUTPUT);
    pinMode(wifiLed, OUTPUT);
    
    // СРАЗУ подаем LOW, чтобы реле не включились при загрузке 🛡️
    digitalWrite(RelayPin1, LOW);
    digitalWrite(RelayPin2, LOW);
    digitalWrite(wifiLed, LOW);

    pinMode(SwitchPin1, INPUT_PULLUP);
    pinMode(SwitchPin2, INPUT_PULLUP);
    pinMode(gpio_reset, INPUT);

    config1.setEventHandler(button1Handler);
    config2.setEventHandler(button2Handler);
    button1.init(SwitchPin1);
    button2.init(SwitchPin2);

    Node my_node = RMaker.initNode("ESP32_2_Relay_System");
    my_switch1.addCb(write_callback);
    my_switch2.addCb(write_callback);
    my_node.addDevice(my_switch1);
    my_node.addDevice(my_switch2);

    RMaker.enableTZService();
    RMaker.enableSchedule();
    RMaker.start();

    WiFiProv.beginProvision(WIFI_PROV_SCHEME_BLE, WIFI_PROV_SCHEME_HANDLER_FREE_BTDM, WIFI_PROV_SECURITY_1, pop, service_name);
    
    // Синхронизируем начальное состояние с приложением
    my_switch1.updateAndReportParam(ESP_RMAKER_DEF_POWER_NAME, false);
    my_switch2.updateAndReportParam(ESP_RMAKER_DEF_POWER_NAME, false);
}

void loop() {
    if(digitalRead(gpio_reset) == LOW) {
        delay(100);
        int startTime = millis();
        while(digitalRead(gpio_reset) == LOW) delay(50);
        int endTime = millis();
        if ((endTime - startTime) > 10000) RMakerFactoryReset(2);
        else if ((endTime - startTime) > 3000) RMakerWiFiReset(2);
    }

    digitalWrite(wifiLed, (WiFi.status() == WL_CONNECTED));
    button1.check();
    button2.check();
}

void button1Handler(AceButton* button, uint8_t eventType, uint8_t buttonState) {
  if (eventType == AceButton::kEventPressed) {
    toggleState_1 = !toggleState_1;
    digitalWrite(RelayPin1, toggleState_1 ? HIGH : LOW);
    my_switch1.updateAndReportParam(ESP_RMAKER_DEF_POWER_NAME, toggleState_1);
  }
}

void button2Handler(AceButton* button, uint8_t eventType, uint8_t buttonState) {
  if (eventType == AceButton::kEventPressed) {
    toggleState_2 = !toggleState_2;
    digitalWrite(RelayPin2, toggleState_2 ? HIGH : LOW);
    my_switch2.updateAndReportParam(ESP_RMAKER_DEF_POWER_NAME, toggleState_2);
  }
}