#include <Wire.h>

const uint8_t SENSOR_ADDR = 0x08;
const unsigned long SAMPLE_INTERVAL = 50; // ms

unsigned long lastSample = 0;
unsigned long startTime = 0;

// CRC checksum verification
uint8_t calculateCRC(uint8_t* data, uint8_t len) {
    uint8_t crc = 0xFF;

    for (uint8_t i = 0; i < len; i++) {
        crc ^= data[i];

        for (uint8_t bit = 0; bit < 8; bit++) {
            if (crc & 0x80) {
                crc = (crc << 1) ^ 0x31;
            } else {
                crc <<= 1;
            }
        }
    }

    return crc;
}

// Send a command to the sensor
bool sendCommand(uint16_t command) {
    Wire.beginTransmission(SENSOR_ADDR);
    Wire.write(command >> 8);
    Wire.write(command & 0xFF);

    return Wire.endTransmission() == 0;
}

// Read and decode sensor measurements
bool readSensor(float &flow, float &temperature,
                uint16_t &flags) {

    uint8_t data[9];

    if (Wire.requestFrom(SENSOR_ADDR, (uint8_t)9) != 9) {
        return false;
    }

    for (int i = 0; i < 9; i++) {
        data[i] = Wire.read();
    }

    // Verify all three checksums
    for (int i = 0; i < 9; i += 3) {
        if (calculateCRC(&data[i], 2) != data[i + 2]) {
            return false;
        }
    }

    int16_t rawFlow =
        (int16_t)((data[0] << 8) | data[1]);

    int16_t rawTemp =
        (int16_t)((data[3] << 8) | data[4]);

    flags = (data[6] << 8) | data[7];

    // SLF3S-0600F scale factors
    flow = rawFlow / 10.0;          // uL/min
    temperature = rawTemp / 200.0; // Celsius

    return true;
}

void setup() {
    Serial.begin(115200);

    Wire.begin();
    Wire.setClock(100000);

    delay(100);

    // Stop any previous measurement
    sendCommand(0x3FF9);
    delay(100);

    // Start continuous measurement in water mode
    if (!sendCommand(0x3608)) {
        Serial.println("# Sensor initialization failed");
        while (true) {
            delay(1000);
        }
    }

    delay(100);

    startTime = millis();

    Serial.println(
        "time_ms,flow_ul_min,temp_c,flags,air,high_flow"
    );
}

void loop() {
    unsigned long now = millis();

    if (now - lastSample >= SAMPLE_INTERVAL) {
        lastSample = now;

        float flow, temperature;
        uint16_t flags;

        if (readSensor(flow, temperature, flags)) {

            Serial.print(now - startTime);
            Serial.print(",");

            Serial.print(flow, 2);
            Serial.print(",");

            Serial.print(temperature, 2);
            Serial.print(",");

            Serial.print(flags);
            Serial.print(",");

            Serial.print((flags & 0x01) != 0);
            Serial.print(",");

            Serial.println((flags & 0x02) != 0);

        } else {
            Serial.println("# Sensor read failed");
        }
    }
}