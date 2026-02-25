#ifndef CAMERA_CONTROL_H
#define CAMERA_CONTROL_H

#include <Arduino.h>

/**
 * @defgroup CameraModule Camera Driver
 * @brief Fuctions for controlling the OV2640 sensor
 * @{
 */

void configESPCamera();

void takeNewPhoto(String path);

/** @} */

#endif