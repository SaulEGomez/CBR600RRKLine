#include "i2c_slave.h"

// ---------------------------------------------------------
// Allocate static memory
// ---------------------------------------------------------
// Memory Map Layout:
// [0] RPM High Byte
// [1] RPM Low Byte
// [2] Vehicle Speed (km/h)
// [3] Engine Coolant Temp (ECT)
// [4] Throttle Position (TPS)
// [5-7] Reserved for future calculations (like Gear Position)
uint8_t MotoClawI2C::memoryMap[I2C_MEMORY_SIZE] = {0};
uint8_t MotoClawI2C::registerPointer = 0;

// ---------------------------------------------------------
// Initialization
// ---------------------------------------------------------
void MotoClawI2C::begin(uint8_t sda, uint8_t scl) {
    // Attach the hardware interrupt callbacks
    Wire.onReceive(onReceiveHandler);
    Wire.onRequest(onRequestHandler);
    
    // Boot the I2C peripheral in slave mode at 100kHz (Standard Mode)
    Wire.begin(I2C_SLAVE_ADDR, sda, scl, 100000); 
}

// ---------------------------------------------------------
// Data Injection (Called by main loop)
// ---------------------------------------------------------
void MotoClawI2C::updateTelemetry(uint8_t rpmHigh, uint8_t rpmLow, uint8_t speed, uint8_t ect, uint8_t tps) {
    // Update the live buffer. The Raspberry Pi will read these 
 
   // asynchronously behind the scenes.
    memoryMap[0] = rpmHigh;
    memoryMap[1] = rpmLow;
    memoryMap[2] = speed;
    memoryMap[3] = ect;
    memoryMap[4] = tps;
}

// ---------------------------------------------------------
// ISR: Master (Pi) sends data to Slave (ESP32)
// ---------------------------------------------------------
void MotoClawI2C::onReceiveHandler(int numBytes) {
    if (numBytes == 0) return;

    // The standard I2C read protocol involves the master first writing a 
    // single byte to tell the slave which register it wants to read from.
    registerPointer = Wire.read();

    // Clear any extra unexpected bytes from the buffer to prevent locking
    while (Wire.available()) {
        Wire.read();
    }
}

// ---------------------------------------------------------
// ISR: Master (Pi) requests data from Slave (ESP32)
// ---------------------------------------------------------
void MotoClawI2C::onRequestHandler() {
    if (registerPointer < I2C_MEMORY_SIZE) {
        // Send the requested data array back to the Pi starting at the requested register.
        // If the Pi asks for 5 bytes starting at register 0, Wire.write handles the block transfer.
        Wire.write(&memoryMap[registerPointer], I2C_MEMORY_SIZE - registerPointer);
    } else {
        // If the Pi requests an invalid memory address, send an error byte
        Wire.write(0xFF); 
    }
}
