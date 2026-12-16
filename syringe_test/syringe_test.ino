// Arduino Uno + A4988 driver
// Nema 17 motor with 400 steps per revolution


const byte STEP_PIN   = 2;
const byte DIR_PIN    = 3;
const byte ENABLE_PIN = 4;

const int STEPS_PER_REV = 400;
const float STEP_ANGLE = 360.0 / SETPS_PER_REV;   // 0.9 degrees

// 900 degree makes the syringe pulley rotate a ful cycle
// 360 * 2.5 = 900
// 400 * 2.5 = 1000

// half_pulse * 2 = miu-second to send a full step pulse to motor
// steps_per_sec = 500000/half_pulse
// degrees_per_sec = 450000/half_pulse
// 500 steps per second -- half pulse 1000

const long STEPS_PER_SEC = 400;
const long DURATION_SEC = 80;
const long TOTAL_STEPS = STEPS_PER_SEC * DURATION_SEC;

void setup() {
    Serial.begin(9600);

    pinMode(STEP_PIN, OUTPUT);
    pinMode(DIR_PIN, OUTPUT);
    pinMode(ENABLE_PIN, OUTPUT);

    digitalWrite(STEP_PIN, LOW);
    enableMotor();

    delay(2000);

    Serial.println("Extrusion started");

    unsigned long t0 = millis();
    // false extrude
    // true inhale
    rotateSteps(TOTAL_STEPS, true, STEPS_PER_SEC);

    unsigned long elapsed = millis() - t0;

    Serial.println("Extrusion finished");
    Serial.print("Total steps: ");
    Serial.println(TOTAL_STEPS);
    Serial.print("Actual duration (ms): ");
    Serial.println(elapsed);
}

void loop() {
    // Run the experiment only once.
}



// Functions

void enableMotor() {
    digitalWrite(ENABLE_PIN, LOW);     // LOW = enabled
    delay(1);
}

void disableMotor() {
    digitalWrite(ENABLE_PIN, HIGH);    // HIGH = disabled
}

void rotateSteps(int steps, bool clockwise, int steps_per_sec) {
    if (clockwise) {
        digitalWrite(DIR_PIN, HIGH);
    }
    else {
        digitalWrite(DIR_PIN, LOW);
    }
    delayMicroseconds(10);

    unsigned long half_pulse = lround(500000.0 / steps_per_sec);

    for (long i = 0; i < steps; i++) {
        digitalWrite(STEP_PIN, HIGH);
        delayMicroseconds(half_pulse);

        digitalWrite(STEP_PIN, LOW);
        delayMicroseconds(half_pulse);
    }
}