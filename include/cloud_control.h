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

char* getPresignedUrl(char* object_name, char* bucket_name);

void uploadPhoto(char* uri, char* file_path);

#endif