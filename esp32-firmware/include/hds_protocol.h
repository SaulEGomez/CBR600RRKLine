#ifndef HDS_PROTOCOL_H
#define HDS_PROTOCOL_H

#include <Arduino.h>

// ---------------------------------------------------------
// Honda HDS Protocol Constants
// ---------------------------------------------------------
#define HDS_BAUD_RATE       10400
#define ECU_TARGET_ADDR     0x11  // The address of the PGM-FI ECU
#define TOOL_SOURCE_ADDR    0xF1  // Our ESP32 acting as a diagnostic tool
#define HDS_FORMAT_BYTE     0x72  // Standard header for diagnostic requests

// ---------------------------------------------------------
// Supported Parameter IDs (PIDs) for 2003-2006 CBR600RR
// ---------------------------------------------------------
enum HondaPID : uint8_t {
    PID_ENGINE_RPM      = 0x00, // 2 Bytes
    PID_VEHICLE_SPEED   = 0x01, // 1 Byte (km/h)
    PID_COOLANT_TEMP    = 0x02, // 1 Byte
    PID_THROTTLE_POS    = 0x03, // 1 Byte
    PID_BATTERY_VOLTAGE = 0x05, // 1 Byte
    PID_MAP_SENSOR      = 0x06, // 1 Byte
    PID_IAT_SENSOR      = 0x07  // 1 Byte
};

// ---------------------------------------------------------
// Interface Class
// ---------------------------------------------------------
class HondaKLineInterface {
private:
    uint8_t rxPin;
    uint8_t txPin;
    bool isConnected;
    HardwareSerial* serialPort;

    // Internal helper for protocol validation
    uint8_t calculateChecksum(uint8_t* buffer, uint8_t length);

public:
    // Constructor allows passing specific pins (defaults to C3 safe pins 4 and 5)
    HondaKLineInterface(uint8_t rx = 4, uint8_t tx = 5);

    // Executes the strict 70ms/120ms bit-banged wake-up pulse
    bool triggerWakeUpSequence();

    // Transmits a properly formatted diagnostic request packet
    void sendRequest(HondaPID pid);

    // Reads the hardware buffer and parses incoming ECU packets
    bool readResponse(uint8_t* outputData, uint8_t& dataLength);
};

#endif // HDS_PROTOCOL_H
