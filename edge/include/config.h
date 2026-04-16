/**
 * @file    config.h
 * @brief   Central definition of mutable system variables.
 * @note    **Project Exclusive:** This file is NOT compatible with C source
 * files.
 * @author  Yutharsan Sivapalan
 * @date    2026-02-26
 */

#include <string>

namespace Device {
/**
 * @brief   Device related signatures
 * @details Device identifiers and other parameters used to uniquely identify
 * and carry out operations of an individual device
 */

/**
 * @brief Unique identifier for single trough(defaut value is "Default")
 *
 */

    /**
     * @brief Unique identifier for single trough(defaut value is "Default")
     * 
     */
    
    extern std::string currentTroughName;
}

#define IOT_ENDPOINT "axd7k647rbmbo-ats.iot.ap-south-1.amazonaws.com"
#define OLED_SDA 14
#define OLED_SCL 3
