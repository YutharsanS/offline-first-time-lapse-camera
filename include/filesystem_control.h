#ifndef FILESYSTEM_CONTROL_H
#define FILESYSTEM_CONTROL_H

#include <ctime>
#include <iostream>
#include <vector>

/**
 * @defgroup PersistentStorage 
 * @brief Functions for flash strorage manegement and SD card
 * @{
 */

 /**
 * @brief Initializes the MicroSD card and creates necessary directories.
 * 
 * This function mounts the MicroSD card using the SD_MMC interface and creates
 * a "/spool" directory if it doesn't already exist.
 */
void initMicroSDCard();

 /**
 * @brief Initializes LittleFS file system
 * 
 * For now, LittleFS is only used for static website serving for configuarations.
 */
void initFileSystem();

/**
 * @brief Stages the all the files in /spool directory
 * @param[out] bool is return to indicate the success of staging
 * @warning uses NON-ATOMIC operations, more reliable approaches to be taken to account failures
*/
bool stageFileForDownload();

/**
 * @brief Excecuted upon POST request to /api/, deletes `/staging` directory 
 * @warning uses NON-ATOMIC operations, more reliable approaches to be taken to account failures
*/
void deleteStagingDirectory();

/**
 * @brief Returns prefix for file names, compatible with ISO 8601 standard and Filesytem safe.
 * @note Returns std::strings, have to be converted into C-Style strings if necessary.
*/
std::string getNewFileName();


/** @} */
#endif