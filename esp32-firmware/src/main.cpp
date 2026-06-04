#include <Arduino.h>
#include "hds_protocol.h"
#include "i2c_slave.h"

// ---------------------------------------------------------
// Instantiate our custom classes
// ---------------------------------------------------------
// Initialize the ECU bus using our safe ESP32-C3 pins (RX:4, TX:5)
HondaKLineInterface ecuBus(4, 5); 

// Initialize the I2C bridge for the Raspberry Pi
MotoClawI2C i2cBridge;

// ---------------------------------------------------------
// Telemetry Cache
// ---------------------------------------------------------
// We store the latest valid data here before passing it to the I2C buffer
uint8_t currentRpmHigh = 0;
uint8_t currentRpmLow  = 0;
uint8_t currentSpeed   = 0;
uint8_t currentEct     = 0;
uint8_t currentTps     = 0;

// ---------------------------------------------------------
// Timing and State Machine Variables
// ---------------------------------------------------------
unsigned long lastRequestTime = 0;
const unsigned long POLLING_INTERVAL = 50; // Milliseconds between ECU requests
int currentPidState = 0; // 0=RPM, 1=Speed, 2=ECT, 3=TPS

void setup() {
    // Start the USB Serial for debugging output to your PC terminal
    Serial.begin(115200);
    delay(1000); 
    Serial.println("\n--- MotoClaw ESP32-C3 Booting ---");

    // 1. Boot up the I2C Slave interface
    // Uses standard safe C3 pins (SDA:8, SCL:9)
    i2cBridge.begin(8, 9);
    Serial.println("[OK] I2C Slave initialized at address 0x42.");

    // 2. Trigger the critical Honda Wake-Up Pulse
    Serial.println("[..] Attempting ECU Wake-Up Sequence...");
    if (ecuBus.triggerWakeUpSequence()) {
        Serial.println("[OK] ECU Wake-Up successful! Starting telemetry loop.");
    } else {
        Serial.println("[FAIL] ECU Wake-Up failed. Check 12V power and K-Line wiring.");
    }
}

void loop() {
    // ---------------------------------------------------------
    // Non-Blocking Polling Loop
    // ---------------------------------------------------------
    if (millis() - lastRequestTime >= POLLING_INTERVAL) {
        lastRequestTime = millis(); // Reset the timer

        uint8_t payload[8]; // Buffer to hold the ECU's response
        uint8_t len = 0;

        // Cycle through the specific parameters we care about
        switch (currentPidState) {
            
            case 0: // Request Engine RPM
                ecuBus.sendRequest(PID_ENGINE_RPM);
                if (ecuBus.readResponse(payload, len) && len == 2) {
                    currentRpmHigh = payload[0];
                    currentRpmLow  = payload[1];
                }
                currentPidState = 1; // Move to the next state
                break;

            case 1: // Request Vehicle Speed
                ecuBus.sendRequest(PID_VEHICLE_SPEED);
                if (ecuBus.readResponse(payload, len) && len == 1) {
                    currentSpeed = payload[0];
                }
                currentPidState = 2;
                break;

            case 2: // Request Coolant Temperature (ECT)
                ecuBus.sendRequest(PID_COOLANT_TEMP);
                if (ecuBus.readResponse(payload, len) && len == 1) {
                    currentEct = payload[0];
                }
                currentPidState = 3;
                break;

            case 3: // Request Throttle Position (TPS)
                ecuBus.sendRequest(PID_THROTTLE_POS);
                if (ecuBus.readResponse(payload, len) && len == 1) {
                    currentTps = payload[0];
                }
                currentPidState = 0; // Loop back to the beginning (RPM)
                break;
        }

        // ---------------------------------------------------------
        // Update the Shared Memory
        // ---------------------------------------------------------
        // Push the freshly cached data to the I2C memory map.
        // Whenever the Raspberry Pi asks for data, the hardware interrupt 
        // will instantly serve these exact values.
        i2cBridge.updateTelemetry(currentRpmHigh, currentRpmLow, currentSpeed, currentEct, currentTps);
    }
}
