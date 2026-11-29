# Smart Motion Detection and Surveillance System

A project concept for a camera-based motion-detection and surveillance system using the Realtek AMB82 Mini. The intended direction includes local video streaming and recording, optional cloud storage and analysis, and notifications. **This repository currently contains documentation only; it does not yet contain the firmware or backend needed to provide those features.**

## Repository status

The tracked project files are `README.md` and `LICENSE`. There is no Arduino sketch, Google Apps Script, dependency manifest, board configuration, or test suite in this repository. As a result:

| Capability | Status in this repository |
| --- | --- |
| Real-time motion detection and green bounding boxes | Not implemented or verified |
| RTSP live streaming | Not implemented or verified |
| Automatic 10-second MP4 recording | Not implemented or verified |
| microSD video storage | Not implemented or verified |
| Wi-Fi connection handling | Not implemented or verified |
| Google Apps Script / Google Drive upload | Not implemented or verified |
| Gemini 2.5 Flash video analysis | Not implemented or verified |
| Telegram video notifications | Not implemented or verified |
| Audio recording | Not implemented; do not assume recorded video includes audio |
| TensorFlow Lite CNN inference | Not implemented or claimed |

These are goals, not working features. No build, device test, or cloud integration can be run from the current repository contents.

## Intended architecture

The following diagram is a **proposed design**, not a description of implemented or tested data flow. Each connection depends on confirming the board SDK, available memory, supported media formats, and service APIs before implementation.

```mermaid
flowchart LR
    Scene[Scene] --> Camera[AMB82 Mini camera]
    Camera -. proposed .-> Motion[Motion detection and overlay]
    Motion -. proposed .-> Stream[RTSP stream]
    Motion -. proposed .-> Recorder[10-second MP4 recording]
    Recorder -. proposed .-> Card[microSD storage]
    Recorder -. proposed .-> Backend[Google Apps Script backend]
    Backend -. proposed .-> Drive[Google Drive]
    Backend -. proposed .-> Gemini[Gemini video analysis]
    Backend -. proposed .-> Telegram[Telegram notification]
```

### Intended event workflow

1. Initialize the camera and connect to Wi-Fi.
2. Detect motion and, if supported by the selected AMB82 SDK APIs, draw a green bounding box over the detected region.
3. Keep the live stream available and record a 10-second clip after a motion event.
4. Save the clip to microSD and optionally queue it for upload.
5. Have a Google Apps Script endpoint validate and store an uploaded clip in Drive, request Gemini analysis, and send a Telegram notification.

Every step above is future work until corresponding source code and hardware tests are added. In particular, the recording container/encoding, storage APIs, upload protocol, and supported camera APIs must be established from the actual board SDK and service documentation rather than assumed.

## Hardware and connections

### Intended hardware

- Realtek AMB82 Mini camera board
- USB cable and a power source appropriate for the board
- Wi-Fi network with internet access for the planned cloud services
- microSD card only if its compatibility and interface are confirmed for the selected board and SDK

No wiring diagram or peripheral pin assignments are available in this repository. Do not connect a card reader, sensors, or other peripherals using guessed pin numbers. Confirm the exact board revision, voltage requirements, pinout, and supported peripherals in the board's official documentation before connecting hardware.

## Installation and configuration

### Current repository

1. Clone or download this repository.
2. Read this README and the MIT `LICENSE`.
3. There is currently no firmware or backend to install, compile, flash, or configure.

### Firmware (when added)

1. Record the exact AMB82 Mini board revision and Arduino core/SDK version used.
2. Install the board support package and libraries using the board vendor's official instructions. Use the SDK examples and API documentation for that exact version.
3. Add the firmware in a clearly named project directory and document its required libraries and versions.
4. Configure secrets locally, outside tracked source files. Before building, verify the selected Arduino workflow can read the local configuration without requiring credentials to be committed.
5. Build and test a minimal camera example first, then add features incrementally and record board, SDK, and test conditions.

There are no verified Arduino IDE or CLI settings, library versions, SDK calls, or firmware build commands in the current repository.

### Google Apps Script and cloud services (when added)

1. Create and deploy a backend only after documenting its request format, access control, upload size limits, and error responses.
2. Store backend-only secrets in Google Apps Script **Script Properties** (for example, provider API keys and a Telegram bot token), not in source files or a public deployment URL.
3. Do not put backend secrets in firmware. If the device needs to authenticate to a backend, use a deliberate device-authentication design; a shared long-lived key embedded in public firmware is not secret.
4. Restrict Drive access and the deployed script's permissions to the minimum needed. Avoid logging tokens, authorization headers, or private video URLs.
5. Test uploads, service failures, and retry behavior with non-sensitive sample data before enabling real recordings.

No Apps Script project, deployment, Gemini integration, Telegram integration, or Google Drive configuration currently exists in this repository.

## Credentials and privacy

- Never commit Wi-Fi passwords, API keys, access tokens, bot tokens, or private deployment URLs.
- Keep any future local configuration file out of version control and verify it is ignored before staging it. No configuration template or `.gitignore` is currently provided.
- Use placeholders in examples and rotate any credential that is accidentally published.
- Treat recordings and motion events as sensitive data. Obtain any required consent, secure storage and network access, and define retention and deletion behavior before deployment.

## Development and testing

There is no code or test infrastructure to build or test yet. When implementation is added, validate each layer separately:

1. Compile a camera-only sketch against the documented AMB82 board package.
2. Test camera initialization, motion detection, and the overlay on-device.
3. Verify RTSP clients can connect and confirm recording duration, container, and playback.
4. Verify microSD behavior for missing, full, and unwritable cards.
5. Exercise Wi-Fi disconnect/reconnect and cloud upload failure/retry cases.
6. Test Apps Script authorization, Drive upload, Gemini errors/quota handling, and Telegram delivery using test credentials.
7. Check that logs and error responses do not disclose secrets or private media links.

Record the board revision, SDK and library versions, test setup, and observed results. Do not describe a feature as working until it has been tested on the target hardware or service.

## Troubleshooting guide

This is a checklist for future implementation; the repository does not yet provide runtime error messages or a working system.

| Symptom | Checks to make |
| --- | --- |
| Firmware does not compile | Confirm the selected board package and library versions match the documented SDK; check the vendor's camera examples and supported APIs. |
| Camera or board does not start | Check board revision, power source, USB cable, and the vendor's initialization examples. |
| microSD is not detected | Confirm the board supports the card/interface, card format and capacity requirements, and wiring from official documentation. |
| Stream or upload is unavailable | Check Wi-Fi association, network reachability, service deployment/access settings, and whether the endpoint expects the documented request format. |
| Cloud request is rejected | Check authorization, request size/format, service quota, and server-side logs; do not print secret values while debugging. |

## Limitations and future work

The repository currently has no executable implementation, so motion accuracy, frame rate, latency, RTSP compatibility, recording duration/format, storage capacity, upload reliability, API quotas, and power use are unknown. Continuous streaming or cloud upload may also be limited by network availability, device resources, or service policies; these constraints need measurement.

Suggested implementation order:

1. Add a minimal, buildable AMB82 firmware project and document the verified SDK/API versions.
2. Implement and test motion detection and the visual overlay.
3. Add and verify streaming, then recording and local storage.
4. Add a documented backend contract and reliable, bounded uploads.
5. Integrate Drive, Gemini, and Telegram one at a time with protected credentials and failure handling.
6. Add repeatable hardware tests, sample configuration instructions, and measured performance/limitations.

Audio recording and TensorFlow Lite CNN inference are not implemented. Do not claim either feature unless it is later added and tested.

## Project layout

Only the README and license are present today. A possible future layout, to adopt only when those components exist, is:

```text
firmware/       AMB82 Arduino project and local, ignored configuration
backend/        Google Apps Script source and deployment instructions
docs/           verified wiring, architecture, and test notes
```

## Contributing

Keep changes consistent with the actual board SDK and tested service interfaces. Include reproducible build/test instructions with new source, and clearly distinguish implemented behavior from planned work. Do not commit credentials, private recordings, build artifacts, or unverified hardware claims.

## License

This project is distributed under the MIT License; see [`LICENSE`](LICENSE).
