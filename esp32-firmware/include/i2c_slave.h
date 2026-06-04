#ifndef I2C_SLAVE_H
#define I2C_SLAVE_H

#include <Arduino.h>
#include <Wire.h>

// ---------------------------------------------------------
// I2C Hardware Configuration
// ---------------------------------------------------------
#define I2C_SLAVE_ADDR 0x42  // Custom address for the MotoClaw ESP32
#define I2C_SDA_PIN 8        // Safe standard I2C pins for ESP32-C3
#define I2C_SCL_PIN 9

// We will expose an 8-byte memory map to the Raspberry Pi
#define I2C_MEMORY_SIZE 8

class MotoClawI2C {
private:
    // Static members required for hardware interrupt callbacks
    static uint8_t memoryMap[I2C_MEMORY_SIZE];
    static uint8_t registerPointer;

    // Interrupt Service Routines (ISRs)
    static void onReceiveHandler(int numBytes);
    static void onRequestHandler();

public:
    // Initializes the hardware peripheral
    void begin(uint8_t sda = I2C_SDA_PIN, uint8_t scl = I2C_SCL_PIN);

    // Called by your main loop to inject fresh ECU data into the shared buffer
    void updateTelemetry(uint8_t rpmHigh, uint8_t rpmLow, uint8_t speed, uint8_t ect, uint8_t tps);
};

#endif // I2C_SLAVE_H
