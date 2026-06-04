import smbus2
import time

class MotoClawI2CReader:
    def __init__(self, bus_num=1, address=0x42):
        self.bus_num = bus_num
        self.address = address
        try:
            self.bus = smbus2.SMBus(self.bus_num)
            print(f"Connected to I2C Bus {self.bus_num}")
        except FileNotFoundError:
            print("CRITICAL: I2C bus not found. Ensure it is enabled via 'sudo raspi-config'.")
            self.bus = None

    def read_telemetry(self):
        # Fallback empty data if bus drops
        if not self.bus:
            return {"rpm": 0, "speed": 0, "ect": 0, "tps": 0}
        
        try:
            # Request 5 bytes from the ESP32 starting at register 0
            # Map: [0]RPM_High, [1]RPM_Low, [2]Speed, [3]ECT, [4]TPS
            data = self.bus.read_i2c_block_data(self.address, 0, 5)
            
            # Bitwise OR to stitch the 16-bit RPM value back together
            rpm = (data[0] << 8) | data[1]
            speed = data[2]
            ect = data[3]
            tps = data[4]
            
            return {
                "rpm": rpm,
                "speed": speed,
                "ect": ect,
                "tps": tps
            }
        except Exception as e:
            print(f"I2C Read Error: {e}")
            return {"rpm": 0, "speed": 0, "ect": 0, "tps": 0}
