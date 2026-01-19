#ifndef FILESYSTEM_CONTROL_H
#define FILESYSTEM_CONTROL_H

/**
 * @defgroup PersistentStorage 
 * @brief Functions for flash strorage manegement and SD card
 * @{
 */

void initMicroSDCard();
void initFileSystem();
bool stageFileForDownload();
void deleteStagingDirectory();


/** @} */
#endif