# The Architecture of the Edge Processing Unit (Camera Module)

## System Level State Diagram

```mermaid
 stateDiagram-v2
    direction TB
    state check_sntp <<choice>>

    [*] --> InitCamera
    InitCamera --> InitWiFi 
    InitWiFi --> InitSNTP
    InitSNTP --> check_sntp
    check_sntp --> MountSD : Synced
    check_sntp --> MountSD : Not Synced (Default time)
    MountSD --> InitLittleFS
    
    note right of InitWiFi
        Re-connects if lost (Blocking)
    end note

    InitLittleFS --> SystemRunning : Initialization Complete

    state SystemRunning {
        direction TB
        
        state ServerTask {
            direction TB
            state Idle
            state ServeUI
            state StreamSD
            state CleaningIMGs
            
            Idle : Listening (Idle)
            ServeUI : Serving UI (Flash)
            StreamSD : TAR Streaming Data (SD)

            [*] --> Idle
            Idle --> ServeUI : GET /
            ServeUI --> Idle : Done(ms)
            Idle --> StreamSD : GET /api/download-all
            StreamSD --> Idle : Complete(minutes)
            Idle --> CleaningIMGs: POST /api/cleanup
            CleaningIMGs --> Idle: Complete(ms )
        }

        --

        state CameraTask {
            direction TB
            state Capture
            state Sleep
            
            Capture : Capture and Save SD
            Sleep : Blocking Delay

            [*] --> Capture
            Capture --> Sleep : Saved
            Sleep --> Capture : Timer

            note right of Sleep
                YIELDS CPU
                Allows Server
            end note
        }
    }
```

## C4 Container Diagram

```mermaid
graph LR
subgraph Client ["Client Device"]
        direction TB
        Browser["Web Browser"]
        Frontend["Frontend App<br/>(React / In Development)"]
        
        Browser <--> Frontend
    end

    linkStyle 0 stroke-width:2px,fill:none,stroke:red;
    Frontend <== "HTTP/1.1 (WiFi 4)<br/>1. Static Assets<br/>2. TAR Stream" ==> WebServer 

    subgraph Device ["ESP32 Timelapse"]
        direction TB
        
        subgraph Firmware ["C++ Firmware"]
            WebServer["Async Web Server"]
            Streamer["TAR Streamer"]
            CamTask["Camera Task"]
        end
        
        subgraph Storage ["Physical Storage"]
            LFS[("LittleFS<br/>(UI Files)")]
            SD[("SD Card<br/>(Raw JPGs)")]
        end
        
        WebServer -- Reads --> LFS
        WebServer -- Invokes --> Streamer
        Streamer -- Reads --> SD
        CamTask -- Writes --> SD
    end
```

## Sequence Diagram (Video Processing)

```mermaid
sequenceDiagram
    participant User
    participant Browser
    participant ESP32
    participant SD Card
    
    User->>Browser: Clicks "Start Processing"
    Browser->>ESP32: GET /api/download-all

    ESP32 ->> SD Card: Open "/spool"
    SD Card ->> SD Card: Rename "/spool" to "/staging"
    Note right of SD Card: Non Atomic Operation 
    SD Card ->> SD Card: Create "/spool"
    SD Card ->> ESP32: Return stage status

    activate ESP32
    Note right of ESP32: Checks isStreaming Lock
    ESP32->>SD Card: Open "/staging" 
    
    loop Data Transmission
        ESP32->>SD Card: Read Block
        SD Card-->>ESP32: Binary Data
        ESP32-->>Browser: Stream (Chunked TAR)
    end
    
    ESP32-->>Browser: Send EOF (Zeros)
    ESP32-->>Browser: Response ClientBatchID (Header)
    deactivate ESP32
    
    loop Client Side Processing
        Browser->>Browser: Untar (Extract from memory)
        Browser->>Browser: Decode JPEG
        Browser->>Browser: Encode MP4 Frame
    end
    
    Browser->>User: Save "timelapse.mp4"

    User ->> Browser: Clicks "Delete"
    Browser ->> ESP32: POST /api/cleanup
    ESP32 ->> SD Card: Open "/staging" 
    loop Image Deletion
        ESP32 ->> SD Card: Open Next File
        SD Card ->> SD Card: Delete if valid (files)
        SD Card ->> SD Card: Delete if valid (directory)
    end

    ESP32 -->> Browser :

    Browser ->> User: Show Feedback
```
