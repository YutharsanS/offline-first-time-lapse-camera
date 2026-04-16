#include <Arduino.h>
#include <SD_MMC.h>
#include <unity.h>

#include "app_constants.h"
#include "filesystem_control.h"

#include <esp_log.h>

static const char *TAG = "TEST_RUNNER";

static bool sd_mounted = false;

void removeDirRecursively(const char *path) {
  if (!SD_MMC.exists(path) || !sd_mounted)
    return;

  File dir = SD_MMC.open(path);
  if (!dir || !dir.isDirectory())
    return;

  File file = dir.openNextFile();
  while (file) {
    if (file.isDirectory()) {
      removeDirRecursively(file.path());
    } else {
      SD_MMC.remove(file.path());
    }
    file = dir.openNextFile();
  }
  SD_MMC.rmdir(path);
}

// helper function for creating dummy file
void createDummyFile(const char *path, const char *content) {

  // create necessary sub directories
  std::string pathStr = path;
  size_t lastSlash = pathStr.find_last_of("/");

  if (lastSlash != std::string::npos) {
    std::string folder = pathStr.substr(0, lastSlash);

    // 2. Create the directory if it doesn't exist
    if (!SD_MMC.exists(folder.c_str())) {
      SD_MMC.mkdir(folder.c_str());
    }
  }

  File f = SD_MMC.open(path, FILE_WRITE);
  if (!f) {
    ESP_LOGE(TAG, "Couldn't open the file: %s", path);
    return;
  }

  f.print(content);
  f.close();
}

// special test fixture - runs after each test
void setUp(void) {
  if (!sd_mounted)
    return;
  // clean state
  if (SD_MMC.exists(Path::ROOT_STAGE)) {
    // may have to recursively delete files
    removeDirRecursively(Path::ROOT_STAGE);
  }

  if (SD_MMC.exists(Path::ROOT_SPOOL)) {
    // may have to recursively delete files
    removeDirRecursively(Path::ROOT_SPOOL);
  }

  SD_MMC.mkdir(Path::ROOT_SPOOL);
}

// special cleanup function - runs after each test for cleanup
void tearDown(void) {
  // No cleanup required after each test.
}

// TEST CASES

// Case 1
// Verify that files DO NOT get deleted without confirmation
void test_files_persist_without_confirmation() {
  const std::string path_o =
      std::string(Path::ROOT_SPOOL) + "/" + "evidence" + ".jpg";
  const std::string path_t =
      std::string(Path::ROOT_STAGE) + "/" + "evidence" + ".jpg";

  createDummyFile(path_o.c_str(), "Test case 1");

  // stage files
  bool staged = stageFileForDownload();

  // assert
  TEST_ASSERT_TRUE(staged);
  TEST_ASSERT_TRUE(SD_MMC.exists(path_t.c_str()));

  // Delay check for persistence
  TEST_ASSERT_TRUE_MESSAGE(SD_MMC.exists(path_t.c_str()),
                           "Data deleted prematurely without confirmation");
}

// Case 2
// Verify that files are deleted after the confirmation
void test_cleanup_after_confirmation() {
  const std::string path_o =
      std::string(Path::ROOT_STAGE) + "/" + "evidence" + ".jpg";

  SD_MMC.mkdir(Path::ROOT_STAGE);
  createDummyFile(path_o.c_str(), "Test 2");

  // execute
  deleteStagingDirectory();

  // assert
  TEST_ASSERT_FALSE_MESSAGE(SD_MMC.exists(Path::ROOT_STAGE),
                            "Staging directory is not removed.");
  TEST_ASSERT_FALSE_MESSAGE(SD_MMC.exists(path_o.c_str()),
                            "File is not deleted after confirmation");
}

// Case 3
//  Verify pre existing stage DOES NOT getting overwritten
void test_staged_retry() {
  const std::string path_old =
      std::string(Path::ROOT_STAGE) + "/" + "evidence_old" + ".jpg";
  const std::string path_new =
      std::string(Path::ROOT_SPOOL) + "/" + "evidence_new" + ".jpg";
  const std::string path_exp =
      std::string(Path::ROOT_STAGE) + "/" + "evidence_new" + ".jpg";
  createDummyFile(path_old.c_str(), "Test 3 - old");
  createDummyFile(path_new.c_str(), "Test 3 - new");

  // execute
  bool staged = stageFileForDownload();

  // assert
  TEST_ASSERT_TRUE(staged);
  TEST_ASSERT_TRUE_MESSAGE(SD_MMC.exists(path_old.c_str()),
                           "Already staged files are replaced upon retry.");
  TEST_ASSERT_FALSE_MESSAGE(
      SD_MMC.exists(path_exp.c_str()),
      "New files are moved to stage without finishing the previous.");
}

// Arduino entry points
void setup() {
        
    Serial.begin(115200);
    
    delay(3000); 

    Serial.println("\n\n--- STARTING TESTS NOW ---\n"); 
    UNITY_BEGIN();

    SD_MMC.setPins(39, 38, 40);
    if (!SD_MMC.begin("/sdcard", true)) {
        ESP_LOGE(TAG, "SD Card Mounting Failed.");
        sd_mounted = false;
        UNITY_END();
        return; 
    } else {
        sd_mounted = true;
        ESP_LOGI(TAG, "SD Card Mounted");
    }

  Serial.begin(115200);

  delay(3000);

  Serial.println("\n\n--- STARTING TESTS NOW ---\n");
  UNITY_BEGIN();

  if (!SD_MMC.begin()) {
    ESP_LOGE(TAG, "SD Card Mounting Failed.");
    sd_mounted = false;
    UNITY_END();
    return;
  } else {
    sd_mounted = true;
    ESP_LOGI(TAG, "SD Card Mounted");
  }

  RUN_TEST(test_files_persist_without_confirmation);
  RUN_TEST(test_cleanup_after_confirmation);
  RUN_TEST(test_staged_retry);

  UNITY_END();
}

void loop() {};
