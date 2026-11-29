#include <Arduino.h>
#include "WiFi.h"
#include "VideoStream.h"
#include "StreamIO.h"
#include "RTSP.h"
#include "MotionDetection.h"
#include "VideoStreamOverlay.h"
#include "AmebaFatFS.h"
#include "Base64.h"
#include "MP4Recording.h"
#include "secrets.h"

// Smart Motion Detection and Surveillance System
// Board/library compatibility: Realtek AMB82 Mini Arduino SDK.
// This version preserves the video-only recording workflow from the
// supplied source. Audio recording is NOT configured in this sketch.

#define CHANNEL_RECORD 0
#define CHANNEL_LIVE   1
#define CHANNELMD      3
#define FILENAME       "AMB82"

String myScript = GOOGLE_SCRIPT_PATH;
String myFoldername = "&myFoldername=AMB82";
String myFilename = "&myFilename=motion_video.mp4";
String myImage = "&myFile=";
const char *myDomain = "script.google.com";

int status = WL_IDLE_STATUS;

VideoSetting configRecord(VIDEO_FHD, CAM_FPS, VIDEO_H264, 0);
VideoSetting configLive(VIDEO_HD, CAM_FPS, VIDEO_H264, 0);
VideoSetting configMD(VIDEO_VGA, 10, VIDEO_RGB, 0);

RTSP rtsp;
StreamIO videoStreamer(1, 1);
StreamIO videoStreamerMD(1, 1);
StreamIO videoStreamerMP4(1, 1);
MotionDetection MD;
AmebaFatFS fs;
WiFiSSLClient wifiClient;
MP4Recording mp4;

volatile bool flag_motion = false;
bool processingMotion = false;

void CamFlash() {
    pinMode(LED_G, OUTPUT);
    for (int i = 0; i < 5; i++) {
        digitalWrite(LED_G, HIGH);
        delay(100);
        digitalWrite(LED_G, LOW);
        delay(100);
    }
}

void mdPostProcess(std::vector<MotionDetectionResult> md_results) {
    OSD.createBitmap(CHANNEL_LIVE);

    if (MD.getResultCount() > 0) {
        for (uint16_t i = 0; i < MD.getResultCount(); i++) {
            MotionDetectionResult result = md_results[i];
            int xmin = (int)(result.xMin() * configLive.width());
            int xmax = (int)(result.xMax() * configLive.width());
            int ymin = (int)(result.yMin() * configLive.height());
            int ymax = (int)(result.yMax() * configLive.height());

            OSD.drawRect(CHANNEL_LIVE, xmin, ymin, xmax, ymax, 3, COLOR_GREEN);
        }
        flag_motion = true;
    } else {
        flag_motion = false;
    }

    OSD.update(CHANNEL_LIVE);
}

bool uploadVideo(File &file, unsigned int fileSize) {
    Serial.println("[INFO] Connecting to Google Apps Script...");

    if (!wifiClient.connect(myDomain, 443)) {
        Serial.println("[ERROR] HTTPS connection failed");
        return false;
    }

    String urlParams = myFoldername + myFilename + myImage;
    unsigned long base64Len = ((fileSize + 2) / 3) * 4;
    unsigned long totalLen = urlParams.length() + base64Len;

    wifiClient.println("POST " + myScript + " HTTP/1.1");
    wifiClient.println("Host: script.google.com");
    wifiClient.println("Content-Length: " + String(totalLen));
    wifiClient.println("Content-Type: application/x-www-form-urlencoded");
    wifiClient.println("Connection: close");
    wifiClient.println();
    wifiClient.print(urlParams);

    // Buffer length is divisible by 3, so intermediate Base64 chunks
    // do not introduce padding in the middle of the encoded stream.
    const int bufSize = 384;
    uint8_t buffer[bufSize];
    char output[base64_enc_len(bufSize) + 5];

    Serial.println("[INFO] Uploading video...");
    while (file.available()) {
        int bytesRead = file.read(buffer, bufSize);
        if (bytesRead > 0) {
            base64_encode(output, (char *)buffer, bytesRead);
            wifiClient.print(output);
            Serial.print(".");
        }
    }

    Serial.println();
    String response;
    unsigned long start = millis();

    while (millis() - start < 20000) {
        while (wifiClient.available()) {
            response += (char)wifiClient.read();
            start = millis();
        }
        if (!wifiClient.connected() && !wifiClient.available()) {
            break;
        }
        delay(10);
    }

    wifiClient.stop();

    Serial.println("[INFO] Server response:");
    Serial.println(response);

    // Treat an HTTP 200 response as transport success. The Apps Script
    // response body should also be checked in the serial output.
    return response.indexOf("200") >= 0;
}

void setup() {
    Serial.begin(115200);

    while (status != WL_CONNECTED) {
        Serial.print("Connecting to SSID: ");
        Serial.println(WIFI_SSID);
        status = WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
        delay(2000);
    }

    pinMode(LED_B, OUTPUT);
    digitalWrite(LED_B, HIGH);
    Serial.println("[INFO] Wi-Fi connected");

    Camera.configVideoChannel(CHANNEL_RECORD, configRecord);
    Camera.configVideoChannel(CHANNEL_LIVE, configLive);
    Camera.configVideoChannel(CHANNELMD, configMD);
    Camera.videoInit();

    rtsp.configVideo(configLive);
    rtsp.begin();

    MD.configVideo(configMD);
    MD.setResultCallback(mdPostProcess);
    MD.begin();

    mp4.configVideo(configRecord);
    mp4.setRecordingDuration(10);
    mp4.setRecordingFileCount(1);
    mp4.setRecordingFileName(FILENAME);

    videoStreamer.registerInput(Camera.getStream(CHANNEL_LIVE));
    videoStreamer.registerOutput(rtsp);
    if (videoStreamer.begin() != 0) {
        Serial.println("[ERROR] RTSP streamer failed");
    }

    videoStreamerMD.registerInput(Camera.getStream(CHANNELMD));
    videoStreamerMD.setStackSize();
    videoStreamerMD.registerOutput(MD);
    if (videoStreamerMD.begin() != 0) {
        Serial.println("[ERROR] Motion-detection streamer failed");
    }

    videoStreamerMP4.registerInput(Camera.getStream(CHANNEL_RECORD));
    videoStreamerMP4.registerOutput(mp4);
    if (videoStreamerMP4.begin() != 0) {
        Serial.println("[ERROR] MP4 streamer failed");
    }

    Camera.channelBegin(CHANNEL_RECORD);
    Camera.channelBegin(CHANNEL_LIVE);
    Camera.channelBegin(CHANNELMD);

    OSD.configVideo(CHANNEL_LIVE, configLive);
    OSD.begin();

    Serial.println("================================");
    Serial.println("System Ready: Motion Detection");
    Serial.println("================================");
}

void loop() {
    if (!flag_motion || processingMotion) {
        delay(50);
        return;
    }

    processingMotion = true;
    flag_motion = false;

    Serial.println("[Motion] Detected. Starting recording...");

    if (!fs.begin()) {
        Serial.println("[ERROR] SD card mount failed");
        processingMotion = false;
        return;
    }

    CamFlash();

    Serial.println("[INFO] Recording for 10 seconds...");
    mp4.begin();
    delay(10000);
    mp4.end();

    Serial.println("[INFO] Waiting for MP4 finalization...");
    delay(8000);

    String filepath = String(fs.getRootPath()) + String(FILENAME) + ".mp4";
    Serial.print("[INFO] Opening: ");
    Serial.println(filepath);

    File file = fs.open(filepath);
    if (!file) {
        Serial.println("[ERROR] Could not open recorded file");
        fs.end();
        processingMotion = false;
        return;
    }

    unsigned int fileSize = file.size();
    Serial.print("[INFO] Video size: ");
    Serial.print(fileSize);
    Serial.println(" bytes");

    if (fileSize < 50000) {
        Serial.println("[WARNING] Video file is smaller than 50 KB");
        file.close();
        fs.end();
        processingMotion = false;
        return;
    }

    bool uploaded = uploadVideo(file, fileSize);
    file.close();
    fs.end();

    if (uploaded) {
        Serial.println("[OK] HTTP upload response received");
    } else {
        Serial.println("[ERROR] Upload may have failed; inspect server response");
    }

    Serial.println("================================");
    processingMotion = false;
    delay(5000);
}

void StreamEnd() {
    videoStreamer.pause();
    videoStreamerMD.pause();
    videoStreamerMP4.pause();
    rtsp.end();

    Camera.channelEnd(CHANNEL_RECORD);
    Camera.channelEnd(CHANNEL_LIVE);
    Camera.channelEnd(CHANNELMD);

    MD.end();
    Camera.videoDeinit();
    delay(1000);
}
