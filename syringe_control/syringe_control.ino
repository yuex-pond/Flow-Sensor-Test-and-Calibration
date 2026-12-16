// Arduino Uno + A4988 driver
// Nema 17 motor with 400 steps per revolution


const byte STEP_PIN   = 2;
const byte DIR_PIN    = 3;
const byte ENABLE_PIN = 4;

const int steps_per_rev = 400;
const float step_angle = 360.0 / steps_per_rev;   // 0.9 degrees

// 900 degree makes the syringe pulley rotate a ful cycle
// 360 * 2.5 = 900
// 400 * 2.5 = 1000

// half_pulse * 2 = miu-second to send a full step pulse to motor
// steps_per_sec = 500000/half_pulse
// degrees_per_sec = 450000/half_pulse
// 500 steps per second -- half pulse 1000

void setup() {
    Serial.begin(9600);

    pinMode(STEP_PIN, OUTPUT);
    pinMode(DIR_PIN, OUTPUT);
    pinMode(ENABLE_PIN, OUTPUT);

    digitalWrite(STEP_PIN, LOW);
    // HIGH = disabled motor
    digitalWrite(ENABLE_PIN, HIGH);  
    Serial.setTimeout(200);
    Serial.println("READY");
}

void loop() {
    // Run the experiment only once per valid START command.
    if (!Serial.available()) return;

    String cmd = Serial.readStringUntil('\n');
    cmd.trim();

    long steps_per_sec = 0;
    long duration_sec = 0;
    char extra;
    if (sscanf(cmd.c_str(), "START,%ld,%ld%c", &steps_per_sec,
               &duration_sec, &extra) != 2 ||
        steps_per_sec < 20 || steps_per_sec > 1000 ||
        duration_sec < 1 || duration_sec > 120) {
        Serial.println("ERROR,invalid_command");
        return;
    }

    long total_steps = steps_per_sec * duration_sec;
    // LOW = enabled motor
    digitalWrite(ENABLE_PIN, LOW);    
    delay(1);

    Serial.print("MOTOR_START,");
    Serial.print(steps_per_sec);
    Serial.print(',');
    Serial.println(duration_sec);
    Serial.flush();

    unsigned long t0 = millis();
    rotateSteps(total_steps, false, steps_per_sec);
    unsigned long elapsed = millis() - t0;

    // Keep motor enabled to hold the plunger position.
    Serial.print("MOTOR_STOP,");
    Serial.print(elapsed);
    Serial.print(',');
    Serial.println(total_steps);
}

// Functions

void rotateSteps(long steps, bool clockwise, long steps_per_sec) {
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
        delayMicroseconds(half_pulse > 16000 ? 16000 : half_pulse);
        if (half_pulse > 16000) delayMicroseconds(half_pulse - 16000);

        digitalWrite(STEP_PIN, LOW);
        delayMicroseconds(half_pulse > 16000 ? 16000 : half_pulse);
        if (half_pulse > 16000) delayMicroseconds(half_pulse - 16000);
    }
}
