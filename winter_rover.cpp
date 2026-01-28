#include <Arduino.h>

// Spark-Prime Snow-Bot Core Logic v1.4
// Hardware: ESP32 + BTS7960 or Sabertooth Driver

#define LEFT_MOTOR_PWM  16
#define RIGHT_MOTOR_PWM 17
#define CURRENT_SENSE_PIN 34 // ADC pin for current sensor
#define LIDAR_RX 16
#define LIDAR_TX 17

// Thresholds defined by World-A physics of wet snow friction
const int STALL_CURRENT = 2500; // Analog value relative to Amps
const int CRUISE_SPEED = 200;   // PWM 0-255
const int GRIND_SPEED = 100;

unsigned long lastscan = 0;
int current_avg = 0;

void setup() {
    Serial.begin(115200);
    pinMode(LEFT_MOTOR_PWM, OUTPUT);
    pinMode(RIGHT_MOTOR_PWM, OUTPUT);
    pinMode(CURRENT_SENSE_PIN, INPUT);

    // 20kHz PWM frequency for silent motor operation (outside human hearing)
    ledcSetup(0, 20000, 8);
    ledcAttachPin(LEFT_MOTOR_PWM, 0);
    ledcSetup(1, 20000, 8);
    ledcAttachPin(RIGHT_MOTOR_PWM, 1);
}

int read_motor_load() {
    // Smoothing filter for noisy current data
    int raw = analogRead(CURRENT_SENSE_PIN);
    current_avg = (current_avg * 0.9) + (raw * 0.1);
    return current_avg;
}

void drive_logic() {
    int load = read_motor_load();

    if (load > STALL_CURRENT) {
        // OVERLOAD DETECTED: The snow is too heavy.
        // Protocol: Stop, Reverse 10cm, Ram forward with higher torque but lower speed.
        stop_motors();
        delay(200);
        reverse_motors(150);
        delay(500); // Back up for 0.5s
        forward_motors(GRIND_SPEED); // Re-engage at high torque/low speed
    } else {
        // STANDARD CRUISE: Clear path
        forward_motors(CRUISE_SPEED);
    }
}

void stop_motors() {
    ledcWrite(0, 0);
    ledcWrite(1, 0);
}

void reverse_motors(int speed) {
    // Hardware specific H-Bridge logic here (simplified for manifest)
    // Assumes driver handles direction via separate pin or signal
}

void forward_motors(int speed) {
    ledcWrite(0, speed);
    ledcWrite(1, speed);
}

void loop() {
    // Main Non-Blocking Loop
    unsigned long currentMillis = millis();

    // Check sensors every 50ms
    if (currentMillis - lastscan >= 50) {
        drive_logic();
        lastscan = currentMillis;
    }
}
