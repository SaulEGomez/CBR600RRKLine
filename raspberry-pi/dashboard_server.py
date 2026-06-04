import asyncio
import json
from fastapi import FastAPI, WebSocket, WebSocketDisconnect
from fastapi.responses import HTMLResponse
from fastapi.staticfiles import StaticFiles
import uvicorn

from mock_ecu  import MockCBR600RR

app = FastAPI()
i2c_reader = MockCBR600RR()

# Mount a directory to serve the frontend CSS and JS files
app.mount("/static", StaticFiles(directory="static"), name="static")

@app.get("/")
async def serve_dashboard():
    # Serve the main HTML file when someone navigates to the Pi's IP address
    with open("static/index.html", "r") as f:
        return HTMLResponse(f.read())

@app.websocket("/ws")
async def telemetry_stream(websocket: WebSocket):
    await websocket.accept()
    print("Dashboard client connected via WebSocket.")
    try:
        while True:
            # 1. Grab fresh ECU data from the ESP32 over I2C
            telemetry = i2c_reader.read_telemetry()
            
            # 2. Fire the JSON payload to the browser
            await websocket.send_text(json.dumps(telemetry))
            
            # 3. Rest for 100ms (Maintains a smooth 10Hz UI refresh rate)
            await asyncio.sleep(0.1)
            
    except WebSocketDisconnect:
        print("Dashboard client disconnected.")

if __name__ == "__main__":
    # Run the server on all network interfaces on port 8000
    uvicorn.run("dashboard_server:app", host="0.0.0.0", port=8000, log_level="info")
