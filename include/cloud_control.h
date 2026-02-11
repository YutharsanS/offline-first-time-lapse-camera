#ifndef CLOUD_CONTROL_H

#define ClOUD_CONTROL_H
/**
 * @file cloud_control.cpp
 * @author Yutharsan Sivapalan
 * @brief AWS S3 bucket and Lambda related implementations
 * @version 1.0
 * @date 2026-02-10
 * 
 */

char* getPresignedUrl(const char* object_name, const char* bucket_name);

bool uploadPhotoToS3(char* uri, uint8_t* buffer, size_t image_size);

#endif