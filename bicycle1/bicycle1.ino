#include <Wire.h>
#include <MPU6050_6Axis_MotionApps20.h>
#include <BLEDevice.h>
#include <BLEUtils.h>
#include <BLEServer.h>

MPU6050 mpu;

// BLE UUIDs
#define SERVICE_UUID        "6E400001-B5A3-F393-E0A9-E50E24DCCA9E"
#define CHARACTERISTIC_UUID "6E400003-B5A3-F393-E0A9-E50E24DCCA9E"

BLECharacteristic *yawCharacteristic;

bool dmpReady = false;
uint16_t packetSize;
Quaternion q;
VectorFloat gravity;
float ypr[3];

void setup() {
  Serial.begin(115200);
  Wire.begin();

  // MPU6050 Setup
  mpu.initialize();
  pinMode(2, OUTPUT); // optional LED indicator
  if (mpu.testConnection()) Serial.println("MPU6050 connected successfully!");
  else Serial.println("MPU6050 connection failed!");

  uint8_t devStatus = mpu.dmpInitialize();

  // Offsets (calibrated values — can tweak if needed)
  mpu.setXGyroOffset(220);
  mpu.setYGyroOffset(76);
  mpu.setZGyroOffset(-85);
  mpu.setZAccelOffset(1788);

  if (devStatus == 0) {
    mpu.setDMPEnabled(true);
    dmpReady = true;
    packetSize = mpu.dmpGetFIFOPacketSize();
    Serial.println("DMP ready!");
  } else {
    Serial.print("DMP init failed (code ");
    Serial.print(devStatus);
    Serial.println(")");
  }

  // BLE Setup
  BLEDevice::init("Helmet_Tracker");
  BLEServer *server = BLEDevice::createServer();
  BLEService *service = server->createService(SERVICE_UUID);
  yawCharacteristic = service->createCharacteristic(
                        CHARACTERISTIC_UUID,
                        BLECharacteristic::PROPERTY_NOTIFY
                      );
  service->start();

  BLEAdvertising *advertising = server->getAdvertising();
  advertising->start();

  Serial.println("Helmet BLE active, waiting for connection...");
}

void loop() {
  if (!dmpReady) return;

  if (mpu.dmpGetCurrentFIFOPacket(mpu.fifoBuffer)) {
    mpu.dmpGetQuaternion(&q, mpu.fifoBuffer);
    mpu.dmpGetGravity(&gravity, &q);
    mpu.dmpGetYawPitchRoll(ypr, &q, &gravity);

    float yaw = ypr[0] * 180/M_PI; // convert radians to degrees
    String yawStr = String(yaw, 2);
    yawCharacteristic->setValue(yawStr.c_str());
    yawCharacteristic->notify();

    Serial.print("Yaw: ");
    Serial.println(yawStr);
    delay(100);
  }
}
