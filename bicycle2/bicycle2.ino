#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEClient.h>
#include <Servo.h>

#define SERVICE_UUID        "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"

Servo headlightServo;
float currentYaw = 0;
BLECharacteristic* yawChar;

class MyClientCallback : public BLEClientCallbacks {
  void onConnect(BLEClient* pclient) {
    Serial.println("Connected to Helmet!");
  }
  void onDisconnect(BLEClient* pclient) {
    Serial.println("Disconnected from Helmet!");
  }
};

bool connectToHelmet(BLEAddress helmetAddress) {
  BLEClient* client = BLEDevice::createClient();
  client->setClientCallbacks(new MyClientCallback());

  if (!client->connect(helmetAddress)) {
    Serial.println("Failed to connect to Helmet!");
    return false;
  }

  BLERemoteService* remoteService = client->getService(SERVICE_UUID);
  if (remoteService == nullptr) return false;

  yawChar = remoteService->getCharacteristic(CHARACTERISTIC_UUID);
  if (yawChar == nullptr) return false;

  return true;
}

class YawNotifyCallback : public BLECharacteristicCallbacks {
  void onNotify(BLECharacteristic* pCharacteristic) {
    std::string value = pCharacteristic->getValue();
    if (value.length() > 0) {
      currentYaw = atof(value.c_str());
      Serial.print("Yaw received: ");
      Serial.println(currentYaw);
    }
  }
};

void setup() {
  Serial.begin(115200);
  BLEDevice::init("Bike_Light");

  // Connect to helmet
  BLEScan* scan = BLEDevice::getScan();
  BLEScanResults foundDevices = scan->start(5);
  bool connected = false;

  for (int i = 0; i < foundDevices.getCount(); i++) {
    BLEAdvertisedDevice device = foundDevices.getDevice(i);
    if (device.getName() == "Helmet_Tracker") {
      connected = connectToHelmet(device.getAddress());
      break;
    }
  }

  if (connected) {
    yawChar->registerForNotify(new YawNotifyCallback());
  } else {
    Serial.println("Helmet not found.");
  }

  headlightServo.attach(18);
  headlightServo.write(90); // center position
}

void loop() {
  // Map yaw (-90 to +90) to servo rotation (0–180)
  int servoPos = map(currentYaw, -90, 90, 0, 180);
  servoPos = constrain(servoPos, 0, 180);

  headlightServo.write(servoPos);
  delay(100);
}
