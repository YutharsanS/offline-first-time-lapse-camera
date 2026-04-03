/**
 * @file    app_constants.h
 * @brief   Central definition of immutable system file paths.
 * * @details This file utilizes modern C++ (C++17) features to define compile-time
 * constants for the file system. It avoids C-style macros to ensure 
 * type safety and proper scoping.
 * * @note    **Project Exclusive:** This file is NOT compatible with C source files.
 * It requires a compiler supporting C++17.
 * * @author  Yutharsan Sivapalan
 * @date    2026-01-16
 */

#pragma once

#include <string_view>

/**
 * @namespace Path
 * @brief     Isolated scope for file system path constants.
 * @details   Using this namespace prevents naming collisions
 * with other libraries or global variables.
 */
namespace Path {

    /**
     * @brief   Root directory for temporary staging files.
     * @details Used for intermediate storage before processing. 
     */
    constexpr const char* ROOT_STAGE = "/staging";

    /**
     * @brief   Directory for queuing data packets.
     * @details Files in this directory are intended for the transmission queue.
     */
    constexpr const char* ROOT_SPOOL = "/spool";

    /**
     * @brief Directory for configuring the setup information.
     * @details Files here stores the device id for the device.
     */
    constexpr const char* ROOT_CONFIG = "/config";
}

/**
 * @namespace Path
 * @brief     Isolated scope for file system path constants.
 * @details   Using this namespace prevents naming collisions
 * with other libraries or global variables.
 */
namespace Time {
    /**
     * @brief   SNTP configurations
     * @details SNTP server, timezone, and offset configurations
     */
    constexpr const char* NTP_SERVER_1 = "pool.ntp.org";
    constexpr const char* NTP_SERVER_2 = "time.nist.gov";
    constexpr const char* TIME_ZONE = "IST-5:30";
    
    /**
     * @brief   Time related constants
     */

    constexpr const unsigned long SNTP_TIMEOUT = 30000; // ms
}

namespace Cloud {
    /**
     * @brief   Cloud service configurations
     * @details API endpoints and authentication tokens for cloud services
     */

    /**
     * @brief AWS lambda function endpoint to get presigned url for file upload(single)
     * 
     */
    constexpr const char* API_ENDPOINT = "https://rhgfpgd76g3shkebufqp3owxre0dzqxh.lambda-url.ap-south-1.on.aws/";

    constexpr const char* EDGE_ENDPOINT = "http://pi-2.local:8080/upload?trough_id=trough_1";
}
