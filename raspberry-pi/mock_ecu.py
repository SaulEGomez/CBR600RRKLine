import time
import math

class MockCBR600RR:
    def __init__(self):
        print("--- MOCK CBR600RR ECU INITIALIZED ---")
        self.start_time = time.time()
        
        # 2006 CBR600RR Physics Constants
        self.idle_rpm = 1350.0
        self.redline = 15000.0
        
        # Factory Transmission Math
        self.primary_reduction = 2.111
        self.final_drive = 2.625  # Standard 42/16 sprockets
        
        # Gear Ratios (1st through 6th)
        self.gear_ratios = {
            1: 2.666,
            2: 1.937,
            3: 1.611,
            4: 1.409,
            5: 1.260,
            6: 1.166
        }
        
        # 180/55-ZR17 rear tire circumference in meters
        self.tire_circumference_m = 1.979 
        
        # Constant multiplier for RPM to Km/h calculation
        self.speed_factor = (self.tire_circumference_m * 60 / 1000) / (self.primary_reduction * self.final_drive)

    def calculate_speed(self, rpm, gear):
        """Calculates exact km/h based on CBR600RR transmission math"""
        if gear == 0 or rpm < self.idle_rpm:
            return 0
        ratio = self.gear_ratios[gear]
        return int((rpm / ratio) * self.speed_factor)

    def read_telemetry(self):
        """Simulates a rider accelerating through the gears over a 30-second loop"""
        elapsed = (time.time() - self.start_time) % 30.0  # 30 second repeating cycle
        
        current_rpm = self.idle_rpm
        current_gear = 1
        current_tps = 0
        
        if elapsed < 2.0:
            # 0-2s: Idling at a stop light
            current_rpm = self.idle_rpm + (math.sin(elapsed * 5) * 50) # Slight idle fluctuation
            current_gear = 1
            current_tps = 0
            
        elif elapsed < 8.0:
            # 2-8s: 1st Gear Pull
            progress = (elapsed - 2.0) / 6.0
            current_rpm = self.idle_rpm + (12000 * progress)
            current_gear = 1
            current_tps = 85 # 85% throttle
            
        elif elapsed < 9.0:
            # 8-9s: Clutch in, shifting to 2nd
            current_rpm = 9000
            current_gear = 2
            current_tps = 0
            
        elif elapsed < 14.0:
            # 9-14s: 2nd Gear Pull
            progress = (elapsed - 9.0) / 5.0
            current_rpm = 9000 + (5000 * progress)
            current_gear = 2
            current_tps = 100 # Wide open throttle
            
        elif elapsed < 15.0:
            # 14-15s: Shifting to 3rd
            current_rpm = 11000
            current_gear = 3
            current_tps = 0
            
        elif elapsed < 22.0:
            # 15-22s: Cruising in 3rd gear
            current_rpm = 8500 + (math.sin(elapsed) * 200)
            current_gear = 3
            current_tps = 15
            
        else:
            # 22-30s: Braking to a stop
            progress = (30.0 - elapsed) / 8.0
            current_rpm = max(self.idle_rpm, 8500 * progress)
            current_gear = 1 if current_rpm < 3000 else 2
            current_tps = 0

        # Calculate exact physical speed for this RPM and gear
        simulated_speed = self.calculate_speed(current_rpm, current_gear)
        
        # Engine temp slowly rises and caps at 95C
        simulated_ect = min(95, int(60 + (time.time() - self.start_time) / 10))

        return {
            "rpm": int(current_rpm),
            "speed": simulated_speed,
            "ect": simulated_ect,
            "tps": current_tps,
            "gear": current_gear # Passing gear down so you can test your UI logic!
        }
