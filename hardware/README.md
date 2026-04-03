# EMG Muscle Sensor → Unity (Firmware)

## What This Does

The ESP32 reads a muscle sensor, detects contraction (1) or rest (0), and serves the state over HTTP on your local Wi-Fi network.

**Your Unity game just needs to poll one URL to get the muscle state.**

---

## Signal Flow

```
Muscle contracts → EMG sensor → ESP32 reads + smooths + thresholds → HTTP server
                                                                        ↓
Unity polls GET /state every frame ← ← ← ← ← ← ← ← ← ← ← ← ← "0" or "1"
```

---

## Hardware Setup

| Component         | Details              |
|-------------------|----------------------|
| Board             | ESP32 DevKit V1      |
| Sensor            | Generic Muscle Sensor v3 |
| Sensor Signal Pin | GPIO 34              |

---

## Libraries & Dependencies

### Firmware Libraries (Arduino IDE)

Both libraries are **built into the ESP32 board package** — no extra installs needed.

| Library        | Purpose                              |
|----------------|--------------------------------------|
| `WiFi.h`       | Wi-Fi station mode connectivity      |
| `WebServer.h`  | Hosts HTTP server on the ESP32       |

### Simulator Libraries (Python)

All are **Python standard library** — no pip installs needed.

| Library              | Purpose                              |
|----------------------|--------------------------------------|
| `http.server`        | HTTP server                          |
| `threading`          | Runs server in background thread     |
| `msvcrt`             | Keyboard input on Windows            |

### Board Package Required

In Arduino IDE → **File → Preferences → Additional Board Manager URLs**, add:

```
https://raw.githubusercontent.com/espressif/arduino-esp32/gh-pages/package_esp32_index.json
```

Then go to **Tools → Board → Board Manager**, search `esp32`, and install **"esp32 by Espressif Systems"**.

Select board: **"ESP32 Dev Module"**

---

## Protocols & Ports

| Layer       | Protocol | Port | Direction               | Details                          |
|-------------|----------|------|-------------------------|----------------------------------|
| Network     | Wi-Fi    | —    | ESP32 → Router          | ESP32 connects as station (STA)  |
| Transport   | TCP      | 80   | Unity → ESP32           | HTTP runs over TCP               |
| Application | HTTP     | 80   | Unity polls ESP32       | GET request/response             |

### Summary

- **Protocol:** HTTP over TCP/IP over Wi-Fi
- **Port:** 80 (default HTTP)
- **Method:** GET
- **Endpoint:** `/state`
- **Response format:** plain text (`"0"` or `"1"`)

---

## HTTP Endpoint

| Method | URL                          | Response        |
|--------|------------------------------|-----------------|
| GET    | `http://<ESP32_IP>/state`    | `0` or `1`      |

- **0** = muscle relaxed
- **1** = muscle contracting
- Response is plain text, no JSON
- CORS enabled (`Access-Control-Allow-Origin: *`)

### Example

```
GET http://192.168.1.42/state

Response: 1
```

---

## How to Get the ESP32's IP Address

1. Open Arduino IDE Serial Monitor (baud rate: **9600**)
2. Reset the ESP32
3. It will print: `Connected! IP: 192.168.x.x`
4. Use that IP in your Unity HTTP requests

---

## Simulator (Test Without Hardware)

A Python script in `simulation/emg_simulator.py` mimics the ESP32 server on your PC.

```
cd C:\Users\E14\Desktop\hardware
py simulation/emg_simulator.py
```

- Press **SPACE** to toggle contraction (0/1)
- Press **Q** to quit
- Poll `http://localhost/state` from Unity — same endpoint as the real ESP32

---

## Unity Integration (C# Example)

```csharp
using UnityEngine;
using UnityEngine.Networking;
using System.Collections;

public class EMGInput : MonoBehaviour
{
    // Replace with actual ESP32 IP from Serial Monitor
    private string esp32URL = "http://192.168.1.42/state";

    public bool isContracting = false;

    void Start()
    {
        StartCoroutine(PollEMG());
    }

    IEnumerator PollEMG()
    {
        while (true)
        {
            UnityWebRequest req = UnityWebRequest.Get(esp32URL);
            yield return req.SendWebRequest();

            if (req.result == UnityWebRequest.Result.Success)
            {
                isContracting = req.downloadHandler.text.Trim() == "1";
            }

            yield return new WaitForSeconds(0.05f); // Poll every 50ms
        }
    }
}
```

Use `isContracting` in your game logic to fire the cannon.

---

## Troubleshooting

| Problem                     | Fix                                                   |
|-----------------------------|-------------------------------------------------------|
| Can't connect to ESP32 URL  | Make sure PC and ESP32 are on the **same Wi-Fi**      |
| Always returns 0            | Threshold might be too high — ask firmware dev to tune |
| Always returns 1            | Threshold might be too low, or sensor not connected    |
| Response is slow            | Reduce poll rate or check Wi-Fi signal strength        |
| Permission error (simulator)| Run terminal as **administrator** (port 80 requires it)|
