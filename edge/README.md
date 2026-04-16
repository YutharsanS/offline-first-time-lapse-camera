# IoTea Project - Edge Processing Unit (Camera Module)

## Overview

The **Edge Processing Unit** is a firmware solution for ESP32-based timelapse camera systems. It provides:

- **Autonomous photograph capture** at configurable intervals
- **Web server** for remote control and data retrieval
- **Streaming capability** to export captured images as TAR archives
- **Cloud integration** via MQTT (AWS IoT Core)
- **OLED display** for real-time system status
- **Dual storage** via SD card (images) and LittleFS (UI files)

This is a PlatformIO-based C++ project with multitasking support. The system runs a camera capture loop and an async web server concurrently.

---

## Project Structure

```
edge/
├── include/           # Header files (declarations & interfaces)
│   ├── app_constants.h        # File system paths (C++17 namespaces)
│   ├── camera_*.h             # Camera control & quality settings
│   ├── display_control.h      # OLED display management
│   ├── filesystem_control.h   # SD & LittleFS abstraction
│   ├── web_server.h           # HTTP endpoint declarations
│   ├── tar_streamer.h         # TAR creation utility
│   ├── wifi_control.h         # WiFi & connectivity
│   ├── time_sync.h            # SNTP time synchronization
│   ├── iotcore.h              # AWS MQTT client
│   └── config.h               # System configuration
│
├── src/               # Source files (implementations)
│   ├── main.cpp              # Firmware entry point & task creation
│   ├── camera_control.cpp    # Camera capture routine
│   ├── display_control.cpp   # OLED text/property rendering
│   ├── filesystem_control.cpp # File system operations
│   ├── web_server.cpp        # HTTP handlers (GET /api/*, POST /api/*)
│   ├── tar_streamer.cpp      # TAR streaming logic
│   ├── wifi_control.cpp      # WiFi connection management
│   ├── time_sync.cpp         # SNTP client
│   ├── iotcore.cpp           # MQTT message handling
│   ├── cloud_control.cpp     # Cloud uplink logic
│   └── data.cpp              # Generic data utilities
│
├── data/              # Embedded UI assets
│   └── index.html            # Web frontend (served from LittleFS)
│
├── test/              # PlatformIO unit tests
│   └── test_upload_transaction.cpp  # Test suite
│
├── config/
│   └── secrets.ini            # WiFi & API credentials (⚠️ NOT in git)
│
└── platformio.ini     # Build configuration for both boards

```

---

## Key Components

### Core Modules

| Module | Purpose | Key Files |
|--------|---------|-----------|
| **Camera** | Capture JPEG images at intervals | `camera_control.*`, `camera_pins.h` |
| **Web Server** | HTTP API for UI & data retrieval | `web_server.*` |
| **Storage** | Manage SD (images) & LittleFS (UI) | `filesystem_control.*` |
| **TAR Streamer** | Package images into TAR for download | `tar_streamer.*` |
| **Display** | OLED status view | `display_control.*` |
| **WiFi** | Network connectivity & reconnection | `wifi_control.*` |
| **Time Sync** | SNTP-based clock synchronization | `time_sync.*` |
| **Cloud** | AWS IoT Core MQTT integration | `iotcore.*`, `cloud_control.*` |

### Task Architecture

The firmware uses **FreeRTOS task scheduling**:

1. **Camera Task** - Captures & saves images (blocking, yields CPU during sleep)
2. **Server Task** - Listens for HTTP requests (async, non-blocking via `ESPAsyncWebServer`)

Both tasks run concurrently; the camera yield allows the server to handle requests.

---

## Web API Reference

### Endpoints

| Method | Path | Handler | Behavior |
|--------|------|---------|----------|
| `GET` | `/` | N/A | Serves `index.html` from LittleFS |
| `GET` | `/api/download-all` | `handleDownload()` | Streams images as TAR, renames spool → staging |
| `POST` | `/api/cleanup` | `handleCleanup()` | Deletes files in staging directory |
| `GET` | `/api/config-get` | `sendConfig()` | Returns device configuration (JSON) |
| `POST` | `/api/config-push` | `receiveConfig()` | Updates device configuration |

### Key Considerations
- **Streaming is NOT thread-safe** – concurrent downloads may cause data corruption
- **Cleanup implementation** is experimental and may be unreliable
- **Non-atomic rename** (spool → staging) may lose images if interrupted

---

## Build & Flash Instructions

### 1. Configure Credentials
Create `config/secrets.ini` with your WiFi and API credentials:

```ini
[common]
ssid_name = YourWiFiSSID
ssid_password = YourWiFiPassword
x-api-key = your-lambda-api-key
```

### 2. Select Target Board
**Freenove ESP32-S3 (Recommended)**
```bash
platformio run --environment freenove_esp32_s3_wroom
```

### Troubleshooting Build Issues

| Issue | Solution |
|-------|----------|
| **`FileNotFoundError: config/secrets.ini`** | Create the file with required credentials |
| **Port not found** | Check `platformio.ini` monitor_port matches your device |
| **Compilation errors (C++11)** | Ensure build_unflags removes `-std=gnu++11`; C++17 is required |
| **PSRAM errors (ESP32-S3)** | Add `-DBOARD_HAS_PSRAM` build flag |

---

## Development Guidelines

### Code Style
- **Language**: C++17 (modern features encouraged: `constexpr`, `string_view`, namespaces)
- **Logging**: Use `ESP_LOG*` macros (`ESP_LOGI`, `ESP_LOGD`, `ESP_LOGE`) with TAG
- **Comments**: Minimal, Doxygen-compatible (`/** @brief ... */`) on public functions
- **Files**: Declaration in `.h`, implementation in `.cpp`


### Expected Behavior
- **First boot**: Initialization logs appear; OLED shows "System Starting..."
- **After WiFi sync**: Display shows device compartment ID, status, confidence
- **Every interval**: Camera captures image, saves to `/spool`
- **User download**: Images moved to `/staging`, streamed as TAR, then cleaned up

---

## Common Issues & Solutions

### Web Server Unresponsive
- **Cause**: Camera blocking in long capture or network I/O
- **Solution**: 
  - Reduce camera sensor resolution (camera_quality_adjustments.h)
  - Use shorter timeouts for SNTP and WiFi

### OLED Display Blank
- **Cause**: I2C initialization failure
- **Solution**:
  - Verify SSD1306 address is `0x3C` (check `display_control.h`)
  - Check I2C pull-ups (4.7kΩ recommended)
  - Inspect solder joints on I2C lines

### WiFi Connection Drops
- **Cause**: Weak signal or SSID mismatch
- **Solution**:
  - Verify `config/secrets.ini` credentials
  - Check router log for MAC address bans
  - Monitor WiFi logs: `ESP_LOGD(TAG, "WiFi status: ...")`

## System Level State Diagram

```mermaid
 stateDiagram-v2
    direction TB
    state check_device_id <<choice>>
    state device_ready <<choice>>

    [*] --> InitCamera
    InitCamera --> InitWiFi 
    InitWiFi --> InitSNTP
    InitSNTP --> MountSD
    MountSD --> InitLittleFS
    InitLittleFS --> InitI2C
    InitI2C --> InitOLED
    InitOLED --> ConnectAWS
    ConnectAWS --> GetDeviceID
    
    note right of InitWiFi
        Blocking: Re-connects if lost
    end note

    note right of ConnectAWS
        MQTT: Subscribe to<br/>tea_factory/troughs/{id}/display
    end note

    GetDeviceID --> SystemRunning : Initialization Complete

    state SystemRunning {
        direction TB
        
        state RuntimeLoop {
            direction TB
            state CheckDeviceID
            state LEDRed
            state LEDGreen
            state CapturePhoto
            state SaveToSpool
            state SetCaptureFlag
            state WaitDelay
            
            CheckDeviceID : Check if ID != 'Default'
            LEDRed : Set LED Red
            LEDGreen : Set LED Green
            CapturePhoto : Capture from Camera
            SaveToSpool : Save JPEG to /spool
            SetCaptureFlag : run_camera_code = false
            WaitDelay : Wait delayTime (10s default)
            
            [*] --> CheckDeviceID
            CheckDeviceID --> device_ready
            device_ready --> LEDGreen : ID Set
            device_ready --> LEDRed : ID Not Set
            LEDGreen --> CapturePhoto
            CapturePhoto --> SaveToSpool
            SaveToSpool --> SetCaptureFlag
            SetCaptureFlag --> WaitDelay
            LEDRed --> WaitDelay
            WaitDelay --> CheckDeviceID
        }
        
        --
        
        state HTTPServer {
            direction TB
            state ServeUI
            state DownloadHandler
            state CleanupHandler
            state ConfigHandlers
            
            ServeUI : GET / → index.html
            DownloadHandler : GET /api/download-all
            CleanupHandler : POST /api/cleanup
            ConfigHandlers : GET/POST /api/config-*
            
            [*] --> ServeUI
            ServeUI --> DownloadHandler : Request
            DownloadHandler --> CleanupHandler : Request
            CleanupHandler --> ConfigHandlers : Request
            ConfigHandlers --> ServeUI : Ready
        }
        
        --
        
        state AWSIntegration {
            [*] --> MQTTSubscribed
            MQTTSubscribed : Listening on<br/>tea_factory/troughs/{id}/display
            MQTTSubscribed --> ReceiveConfig : Message
            ReceiveConfig --> UpdateDisplay : Deserialize JSON
            UpdateDisplay --> MQTTSubscribed
        }
    }
```

## C4 Container Diagram

```mermaid
graph TB
    subgraph Cloud ["AWS Cloud"]
        MQTT["AWS IoT Core<br/>(MQTT Broker)"]
        Topic["Topic:<br/>tea_factory/troughs/{id}/display"]
        MQTT --- Topic
    end

    subgraph Client ["Client Device"]
        direction TB
        Browser["Web Browser"]
    end

    subgraph Device ["ESP32-S3 + Peripherals"]
        direction TB
        
        subgraph Firmware ["C++ Firmware"]
            Main["Main Loop"]
            WebServer["Async Web Server"]
            Streamer["TAR Streamer"]
            CamTask["Camera Task"]
            MQTTClient["MQTT Client"]
        end
        
        subgraph Sensors ["Sensors & Actuators"]
            Camera["OV2640 Camera"]
            OLED["SSD1306 OLED<br/>(I2C)"]
            LED["RGB LED<br/>(Neopixel)"]
        end
        
        subgraph Storage ["Persistent Storage"]
            Spool[("/spool<br/>(Active)")]
            Staging[("/staging<br/>(Download)")]
            LFS[("LittleFS<br/>(UI Files)")]
        end
        
        Main --> CamTask
        Main --> WebServer
        CamTask --> Camera
        CamTask --> Spool
        CamTask --> LED
        WebServer --> LFS
        WebServer --> Streamer
        Streamer --> Staging
        MQTTClient --> OLED
        Main --> MQTTClient
    end

    Browser <-- "HTTP/1.1<br/>(WiFi)" --> WebServer
    MQTTClient <-- "MQTT/TLS<br/>(WiFi)" --> MQTT
    
    style Cloud fill:#e1f5ff
    style Firmware fill:#f3e5f5
    style Sensors fill:#fff3e0
    style Storage fill:#f1f8e9
```
