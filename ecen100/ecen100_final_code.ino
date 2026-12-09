/* To run this code on esp32, download the included libraries.
Built in the Arduino IDE
Lines 8 - 52 are pin and variable set up,
Lines 55 - 156 set up functions
Past 156 are the standard set up and loop function from arduino ide
A few of the libraries do not match the standard library name
This is because I ran a PowerRename automation on the folder where my arduino files are held changing a few library names
To run on a different device, update the library names */

#include <Adafruit_Vl53l0x.h> // Does not match standard
#include <SPI.h>
#include <Dht.h> // Does not match standard
#include <BluetoothSerial.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>

void light_auto();
void proximity();

// I2C adress for VL53L0X ToF is 0x29
Adafruit_VL53L0X lox = Adafruit_VL53L0X();
#define DHTTYPE DHT22
#define DHTPIN 33
DHT dht(DHTPIN, DHTTYPE); // DHT setup sourced from Weather Station project doc. 
const int pir_pin = 32;
const int lm_ls_pin = 25;
const int led = 13;
const int relay[2] = {26, 27};
const int pot_pin = 34;

#define SERVICE_UUID "3ff2cc31-1d89-4f95-8f77-2153875a92a2"
#define SENSOR_UUID "be8a533f-24a5-4d11-9765-03299dea1b00"
#define COMMAND_UUID "25f7e02b-64e4-4ca3-ab6c-b32aed2e8c04"

BLEServer *ble_server = nullptr;
BLECharacteristic *sensor_characteristic = nullptr;
bool device_connected = false;

float temp = 0;
float hum = 0;
float read_pot = 0;
float f = 0;
int distance_mm = -1;

// I used AI to help me identify what specific model of the photosensitive model and IRD works in order to be able to code it
// I used the PIR sensor project to help me write the code to run the PIR sensor
int read_ls = 0;
int read_pir = 0;
int run_relay0 = 0; // HIGH turns on the light when ligh_mode is LOW. 
int light_mode = 1; // HIGH is auto mode
int run_relay1 = 0; // HIGH turns on the speaker, should be LOW by defalt (Will be the fan once I upgrade the project)
int presence_mode = 1; // On/Off for PIR/ToF to turn on light

class DashboardServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *server) override {
    device_connected = true;
  }

  void onDisconnect(BLEServer *server) override {
    device_connected = false;
    server->getAdvertising()->start();
  }
};

class DashboardCommandCallbacks : public BLECharacteristicCallbacks {
  void onWrite(BLECharacteristic *characteristic) override {
    String command = characteristic->getValue();
    command.trim();

    if (command == "TOGGLE_RELAY0") {
      run_relay0 = !run_relay0;
    }
    else if (command == "TOGGLE_RELAY1") {
      run_relay1 = !run_relay1;
    }
  }
};

String jsonNumber(float value) {
  return isnan(value) ? "null" : String(value, 1);
}

void data(){
  if (!device_connected) {
    return;
  }

  String payload = "{\"t\":" + jsonNumber(temp) +
                   ",\"f\":" + jsonNumber(f) +
                   ",\"h\":" + jsonNumber(hum) +
                   ",\"l\":" + String(read_ls) +
                   ",\"m\":" + String(read_pir) +
                   ",\"d\":" + String(distance_mm) +
                   ",\"p\":" + String(read_pot, 0) +
                   ",\"r0\":" + String(run_relay0) +
                   ",\"r1\":" + String(run_relay1) + "}";

  sensor_characteristic->setValue(payload.c_str());
  sensor_characteristic->notify();
};

void light_auto() {
   if (light_mode == 1) {
     if (read_ls == 1) {
       digitalWrite (relay[0], LOW);
       Serial.printf("\nIt is currently dark\n");
     }
     else{
       digitalWrite(relay[0], HIGH);
       Serial.printf("It is currently bright\n");
     }
   } 
   else if (run_relay1 == 1) {
     digitalWrite (relay[0], LOW);
   }
  else{
     digitalWrite(relay[0], HIGH);
  }
}

void proximity () {
  if (presence_mode == 1) {
    read_pir = digitalRead(pir_pin);
    VL53L0X_RangingMeasurementData_t distance;
    lox.rangingTest(&distance, false); // pass in 'true' to get debug data printout!
    distance_mm = distance.RangeStatus != 4 ? distance.RangeMilliMeter : -1;
    if (read_pir == 1) {
      digitalWrite (led, HIGH);
      if (distance.RangeStatus != 4) {  // phase failures have incorrect data
        Serial.print("Distance (cm): \n"); Serial.println(distance.RangeMilliMeter);
        Serial.printf("Someone is close\n");
      }
      else {
        Serial.println("Out of range\n");
        Serial.printf("Someone may be close\n");
      }
    }
    else {
      digitalWrite (led, LOW);
      Serial.printf("Nobody is near\n");
    }
  }
  else {
    Serial.printf("Presence sensors are currently disabled");
  }
}

void speaker () {
  if (run_relay1 == 1){
    digitalWrite (relay[1], LOW);
  }
  else {
    digitalWrite (run_relay1, HIGH);
  }
}

void setup() {
  Serial.begin(115200);

  BLEDevice::init("Hyrum's IoT Workbench");
  BLEDevice::setMTU(185);
  ble_server = BLEDevice::createServer();
  ble_server->setCallbacks(new DashboardServerCallbacks());
  BLEService *dashboard_service = ble_server->createService(SERVICE_UUID);
  sensor_characteristic = dashboard_service->createCharacteristic(
    SENSOR_UUID,
    BLECharacteristic::PROPERTY_READ | BLECharacteristic::PROPERTY_NOTIFY
  );
  sensor_characteristic->addDescriptor(new BLE2902());
  BLECharacteristic *command_characteristic = dashboard_service->createCharacteristic(
    COMMAND_UUID,
    BLECharacteristic::PROPERTY_WRITE
  );
  command_characteristic->setCallbacks(new DashboardCommandCallbacks());
  dashboard_service->start();
  ble_server->getAdvertising()->addServiceUUID(SERVICE_UUID);
  ble_server->getAdvertising()->start();

  dht.begin();

  /*Code controlling the ToF sensor was taken from:
  https://cdn-learn.adafruit.com/downloads/pdf/adafruit-vl53l0x-micro-lidar-distance-sensor-breakout.pdf
  Code copied from example of VL53LOX example in the Adafruit_VL53LOX example code
  AI was used to debug ToF sensor issues
  */
  if (!lox.begin()) { 
    Serial.println("Failed to initialize VL53L0X");
    while (true) {
      delay(1000);
    }
  }

  // I consulted AI to make sure that I am using the currect input functions and am not needing the included pullup and pulldown functions
  pinMode(pir_pin, INPUT);
  pinMode(lm_ls_pin, INPUT);
  pinMode(led, OUTPUT);
  
  for (int i = 0; i < 2; i++) {
  pinMode(relay[i], OUTPUT);
  digitalWrite(relay[i], HIGH); // initially off for active-low relays. I think AI helped me debug here.
  }

  delay(100);

  Serial.print("Starting Up\n");
  delay(30000); //Taken from PIR sensor project doc

}

void loop() {
  read_ls = digitalRead(lm_ls_pin);
  read_pot = analogRead(pot_pin);

  // Read humidity
  hum = dht.readHumidity();
  // Read temperature in Celsius
  temp = dht.readTemperature();
  //read temperature in Farenhiet
  f = dht.readTemperature(true);

  light_auto(); // run_relay0, read_ls, relay[0], currently an yellow LED, to be lamp
  proximity(); // read_pir, led, distance_mm
  speaker(); // relay[1] to be fan
  
  Serial.printf("Potentiometer Value: %.2f \n", read_pot);
  Serial.printf("Humidity: %.1f % \nTemperature: %1.f C | Temperature %1.f F\n\n", hum, temp, f);

  data();

  delay(2000);
}
