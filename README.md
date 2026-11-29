# Smart Motion Detection and Surveillance System

An AMB82 Mini-based surveillance prototype that detects motion, highlights detected regions, provides RTSP live video, records short MP4 clips to microSD, and can send recordings to a Google Apps Script backend for Google Drive storage, Gemini video description, and Telegram notification.

## Repository contents

```text
firmware/amb82_motion_surveillance/
  amb82_motion_surveillance.ino
  secrets.h.example
google-apps-script/
  Code.gs
docs/
  IEEE_B21.docx
```

## Features represented by the supplied firmware/backend

- Realtek AMB82 Mini camera stream configuration
- Motion detection using the SDK `MotionDetection` component
- Green motion-region overlay on the live channel
- RTSP live video stream
- 10-second H.264 MP4 recording to microSD
- HTTPS upload to a Google Apps Script web app
- Google Drive video storage
- Optional Gemini video description
- Optional Telegram video notification

## Important: implementation versus paper

The included IEEE paper describes a TensorFlow Lite CNN, on-device Edge AI classification, and HTTP alerts to an Android application. The supplied Arduino sketch instead uses the AMB82 SDK `MotionDetection` API and RTSP/MP4 components. The supplied Google Apps Script adds Google Drive, Gemini, and Telegram processing. These are related project materials, but they are not identical implementations. Do not claim the sketch runs a TFLite CNN or sends alerts to an Android app unless those components are actually implemented and tested.

## Audio status

The provided Arduino sketch configures H.264 video recording only. It does **not** configure a microphone input or audio encoder. Therefore, this repository version must be described as video-only recording until audio capture and muxing are implemented and tested with the exact AMB82 board package.

## Hardware/software

- Realtek AMB82 Mini camera module
- microSD card supported by the board
- Arduino IDE with the compatible Realtek/Ameba board package and libraries
- Wi-Fi network
- Google Apps Script web app (optional cloud workflow)
- Gemini API key (optional analysis)
- Telegram bot and chat (optional notifications)

Exact library/API availability depends on the installed AMB82 SDK version. Compile and test on the target board before relying on it.

## Firmware setup

1. Open `firmware/amb82_motion_surveillance/` in your Arduino project workflow.
2. Copy `secrets.h.example` to `secrets.h`.
3. Fill in your Wi-Fi SSID/password and Apps Script deployment path in `secrets.h`.
4. Keep `secrets.h` private. It is excluded by `.gitignore`.
5. Select the correct AMB82 Mini board and port in Arduino IDE.
6. Install/select the compatible Realtek camera, RTSP, motion detection, filesystem, Base64, and MP4 libraries.
7. Upload and inspect Serial Monitor output at 115200 baud.

The sketch records a 10-second clip and expects the resulting file to be `AMB82.mp4` in the SD card root. Verify the actual filename/path produced by your installed SDK.

## Google Apps Script setup

1. Create a Google Apps Script project and paste `google-apps-script/Code.gs`.
2. In **Project Settings → Script properties**, add:
   - `TELEGRAM_BOT_TOKEN`
   - `TELEGRAM_CHAT_ID`
   - `GEMINI_API_KEY`
3. Deploy as a web app and configure access deliberately for your use case.
4. Copy the deployment path into your private `secrets.h`.
5. Test with a small, non-sensitive video first.

Google Apps Script request-size, execution-time, Drive, Gemini API, and Telegram limits may affect larger clips. The example uses a form-encoded Base64 request; large files may require a different upload design. Check logs and actual HTTP responses rather than assuming an upload succeeded.

## Security and privacy

- Never commit Wi-Fi passwords, API keys, bot tokens, chat IDs, or private deployment URLs.
- If any real credentials were previously posted publicly, rotate/revoke them.
- Record only where permitted and notify people where required.
- Restrict access to the Drive folder, Telegram chat, and Apps Script deployment.
- Review video retention and deletion practices.

## Known limitations

- Audio capture is not implemented in the included firmware.
- The RTSP address is not printed by this sketch; consult the board SDK documentation for the correct stream URL.
- Motion events are handled sequentially; this is not a robust event queue.
- The upload path and large Base64 form body need testing against Apps Script limits.
- The sketch has not been compiled or hardware-tested as part of this starter package.

## License

See `LICENSE`. Confirm that the license is appropriate for all third-party libraries and included project materials before public release.
