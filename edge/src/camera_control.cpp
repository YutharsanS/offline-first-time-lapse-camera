/**
 * @file camera_control.cpp
 * @author Yutharsan Sivapalan
 * @brief Implementation of the OV260 camera interface
 * @version 1.0
 * @date 2026-01-08
 *
 */

#include "app_constants.h"
#include "cloud_control.h"
#include "config.h"
#include "utils.h"
#include <camera_control.h>
#include <camera_pins.h>
#include <camera_quality_adjustments.h>

// camera libraries
#include <esp_camera.h> // having camera related operations, buit in board
#include <soc/soc.h>    // has low level definitions

// sd libs
#include <SD_MMC.h>

// logging
#include <esp_log.h>

static const char *TAG = "CAMERA";

void configESPCamera() {
  ESP_LOGI(TAG, "Initializing the camera module...");
  // Configure Camera parameters

  // Object to store the camera configuration parameters
  camera_config_t config;

  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format =
      PIXFORMAT_JPEG; // Choices are YUV422, GRAYSCALE, RGB565, JPEG

  // Select lower framesize if the camera doesn't support PSRAM
  if (psramFound()) {
    config.frame_size =
        FRAMESIZE_UXGA;       // FRAMESIZE_ + QVGA|CIF|VGA|SVGA|XGA|SXGA|UXGA
    config.jpeg_quality = 10; // 10-63 lower number means higher quality
    config.fb_count = 2;
  } else {
    config.frame_size = FRAMESIZE_SVGA;
    config.jpeg_quality = 12;
    config.fb_count = 1;
  }

  // Initialize the Camera
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    ESP_LOGE(TAG, "Camera init failed: %s (0x%x)", esp_err_to_name(err), err);
    return;
  }

  // Camera quality adjustments
  sensor_t *s = esp_camera_sensor_get();

  // Apply camera settings
  s->set_brightness(s, CAM_BRIGHTNESS);
  s->set_contrast(s, CAM_CONTRAST);
  s->set_saturation(s, CAM_SATURATION);
  s->set_special_effect(s, CAM_SPECIAL_EFFECT);
  s->set_whitebal(s, CAM_WHITEBAL);
  s->set_awb_gain(s, CAM_AWB_GAIN);
  s->set_wb_mode(s, CAM_WB_MODE);
  s->set_exposure_ctrl(s, CAM_EXPOSURE_CTRL);
  s->set_aec2(s, CAM_AEC2);
  s->set_ae_level(s, CAM_AE_LEVEL);
  s->set_aec_value(s, CAM_AEC_VALUE);
  s->set_gain_ctrl(s, CAM_GAIN_CTRL);
  s->set_agc_gain(s, CAM_AGC_GAIN);
  s->set_gainceiling(s, (gainceiling_t)CAM_GAIN_CEILING);
  s->set_bpc(s, CAM_BPC);
  s->set_wpc(s, CAM_WPC);
  s->set_raw_gma(s, CAM_RAW_GMA);
  s->set_lenc(s, CAM_LENC);
  s->set_hmirror(s, CAM_HMIRROR);
  s->set_vflip(s, CAM_VFLIP);
  s->set_dcw(s, CAM_DCW);
  s->set_colorbar(s, CAM_COLORBAR);

  ESP_LOGD(TAG, "Camera OK!");
}

void takeNewPhoto(String path) {
  // Setup frme buffer
  camera_fb_t *fb =
      esp_camera_fb_get(); // pointer since pass by value requried memory
                           // allocation of large amount of image data

  if (!fb) {
    ESP_LOGE(TAG, "Camera capture failed");
    return;
  }

  char *url = NULL;

  // get presigned URL (returns NULL on failure)
  String awsPath = String(Device::currentTroughName.c_str()) + "/" + path;
  url = getPresignedUrl(awsPath.c_str(), "iotea-01012003");

  // Persistent storage either cloud or SD card
  if (url) {
    ESP_LOGD(TAG, "Uploading photo to URL: %s", SAFE_STR(url));
    uploadPhotoToS3(url, fb->buf, fb->len);
  } else {
    ESP_LOGD(TAG, "No URL, fallback to SD card");

    String photoPath = Path::ROOT_SPOOL + String("/") + path;

    // Save picture to microSD card
    fs::FS &fs = SD_MMC; // create file system abstraction
    File file =
        fs.open(photoPath.c_str(),
                FILE_WRITE); // c style character array for underlying C code
    if (!file) {
      Serial.println("Failed to open file in write mode");
    } else {
      file.write(fb->buf, fb->len); // payload, payload length
      ESP_LOGD(TAG, "Saved file to path: %s\n", photoPath.c_str());
    }

    // cleanup
    file.close();
  }

  // return the frambe buffer back to the driver for reuse
  esp_camera_fb_return(fb);
}
