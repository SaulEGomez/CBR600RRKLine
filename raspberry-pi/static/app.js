// Connect to the WebSocket endpoint served by FastAPI
const ws = new WebSocket(`ws://${window.location.host}/ws`);

// Grab DOM elements
const rpmEl = document.getElementById('rpm-val');
const speedEl = document.getElementById('speed-val');
const ectEl = document.getElementById('ect-val');
const tpsEl = document.getElementById('tps-val');

// Listen for incoming data packets
ws.onmessage = function(event) {
    const data = JSON.parse(event.data);
    
    // Instantly inject the live values into the HTML
    rpmEl.textContent = data.rpm;
    speedEl.textContent = data.speed;
    ectEl.textContent = data.ect;
    tpsEl.textContent = data.tps;
};

ws.onopen = () => console.log("MotoClaw Live Stream Connected!");
ws.onclose = () => console.log("MotoClaw Stream Disconnected. Reconnecting...");
