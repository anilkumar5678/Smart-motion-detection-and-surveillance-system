// Smart Motion Detection and Surveillance System
// Google Apps Script Web App
//
// Configure Script Properties (Project Settings > Script properties):
// TELEGRAM_BOT_TOKEN = your Telegram bot token
// TELEGRAM_CHAT_ID   = your Telegram chat ID
// GEMINI_API_KEY     = your Gemini API key
//
// Do not commit real credentials to a public repository.

function getConfig_() {
  var props = PropertiesService.getScriptProperties();
  return {
    botToken: props.getProperty("TELEGRAM_BOT_TOKEN"),
    chatId: props.getProperty("TELEGRAM_CHAT_ID"),
    geminiApiKey: props.getProperty("GEMINI_API_KEY")
  };
}

function doPost(e) {
  var folderName = "AMB82";
  var fileName = "motion_video.mp4";

  try {
    if (!e || !e.parameter) {
      throw new Error("No POST parameters received");
    }

    if (e.parameter.myFoldername) folderName = e.parameter.myFoldername;
    if (e.parameter.myFilename) fileName = e.parameter.myFilename;

    var data = e.parameter.myFile || "";
    Logger.log("Received Base64 characters: " + data.length);

    if (!data || data.length < 100) {
      throw new Error("No video data received");
    }

    // application/x-www-form-urlencoded decodes '+' as a space.
    data = data.replace(/ /g, "+");
    data = data.replace(/-/g, "/");
    while (data.length % 4 !== 0) data += "=";

    var decoded = Utilities.base64Decode(data);
    var blob = Utilities.newBlob(decoded, "video/mp4", fileName);
    var blobSize = blob.getBytes().length;

    Logger.log("Decoded video: " + fileName + " (" + blobSize + " bytes)");
    if (blobSize < 50000) {
      throw new Error("Video is smaller than 50 KB");
    }

    var folder = getOrCreateFolder_(folderName);
    var videoFile = folder.createFile(blob);
    var fileUrl = videoFile.getUrl();

    var analysis = analyzeVideoWithGemini_(blob);
    var analysisName = fileName.replace(/\.mp4$/i, "") + "_analysis.txt";
    folder.createFile(Utilities.newBlob(analysis, "text/plain", analysisName));

    var config = getConfig_();
    var caption = "Motion detected\n\nAI analysis:\n" + analysis +
                  "\n\nGoogle Drive:\n" + fileUrl;

    if (config.botToken && config.chatId) {
      sendVideoToTelegram_(blob, caption, config.botToken, config.chatId);
    } else {
      Logger.log("Telegram not configured; skipping Telegram notification.");
    }

    return ContentService.createTextOutput("Success: video saved");
  } catch (err) {
    Logger.log("Processing error: " + err);
    notifyError_(String(err));
    return ContentService.createTextOutput("Error: " + err);
  }
}

function getOrCreateFolder_(folderName) {
  var folders = DriveApp.getFoldersByName(folderName);
  return folders.hasNext() ? folders.next() : DriveApp.createFolder(folderName);
}

function analyzeVideoWithGemini_(videoBlob) {
  var config = getConfig_();
  if (!config.geminiApiKey) {
    return "Gemini analysis skipped: GEMINI_API_KEY is not configured.";
  }

  try {
    var base64Video = Utilities.base64Encode(videoBlob.getBytes());
    var url = "https://generativelanguage.googleapis.com/v1beta/models/" +
              "gemini-2.5-flash:generateContent?key=" +
              encodeURIComponent(config.geminiApiKey);

    var payload = {
      contents: [{
        parts: [
          {
            text: "Summarize the visible activity in this security-camera clip " +
                  "in 2-3 sentences. Avoid identifying people. Mention only " +
                  "observable actions and relevant scene changes."
          },
          {
            inlineData: {
              mimeType: "video/mp4",
              data: base64Video
            }
          }
        ]
      }]
    };

    var response = UrlFetchApp.fetch(url, {
      method: "post",
      contentType: "application/json",
      payload: JSON.stringify(payload),
      muteHttpExceptions: true
    });

    var code = response.getResponseCode();
    var body = response.getContentText();
    if (code !== 200) {
      Logger.log("Gemini HTTP " + code + ": " + body);
      return "Gemini analysis unavailable (HTTP " + code + ").";
    }

    var result = JSON.parse(body);
    var parts = result.candidates &&
                result.candidates[0] &&
                result.candidates[0].content &&
                result.candidates[0].content.parts;

    if (parts && parts.length && parts[0].text) return parts[0].text;
    return "Gemini returned no text analysis.";
  } catch (err) {
    Logger.log("Gemini error: " + err);
    return "Gemini analysis unavailable: " + err;
  }
}

function sendVideoToTelegram_(videoBlob, caption, botToken, chatId) {
  var url = "https://api.telegram.org/bot" + botToken + "/sendVideo";
  var response = UrlFetchApp.fetch(url, {
    method: "post",
    payload: {
      chat_id: chatId,
      video: videoBlob,
      caption: caption
    },
    muteHttpExceptions: true
  });

  var code = response.getResponseCode();
  Logger.log("Telegram HTTP response: " + code);
  if (code !== 200) {
    Logger.log("Telegram error body: " + response.getContentText());
    sendTelegramText_(caption + "\n\nVideo upload to Telegram failed.", botToken, chatId);
  }
}

function sendTelegramText_(message, botToken, chatId) {
  var url = "https://api.telegram.org/bot" + botToken + "/sendMessage";
  UrlFetchApp.fetch(url, {
    method: "post",
    payload: { chat_id: chatId, text: message },
    muteHttpExceptions: true
  });
}

function notifyError_(message) {
  var config = getConfig_();
  if (!config.botToken || !config.chatId) return;
  try {
    sendTelegramText_("Surveillance system processing error:\n" + message,
                     config.botToken, config.chatId);
  } catch (err) {
    Logger.log("Error notification failed: " + err);
  }
}
