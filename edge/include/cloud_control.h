#ifndef CLOUD_CONTROL_H

#define CLOUD_CONTROL_H
/**
 * @file cloud_control.h
 * @author Yutharsan Sivapalan
 * @brief AWS S3 bucket and Lambda related implementations
 * @version 1.0
 * @date 2026-02-10
 * 
 */

/**
 * @brief Retrieves a presigned URL from AWS Lambda for S3 object upload
 * 
 * This function makes an HTTP request to an AWS Lambda function to generate
 * a presigned URL that allows temporary upload access to a specific S3 object.
 * The presigned URL expires after a configured time period.
 * 
 * @param object_name The name/key of the object in the S3 bucket
 * @param bucket_name The name of the S3 bucket where the object will be stored
 * @return char* Pointer to the presigned URL string on success, NULL on failure
 * 
 * @note The default expiration time is 5 mins, hardcoded into the function
 * @warning Ensure both parameters are valid null-terminated constant character arrays
 */
char* getPresignedUrl(const char* object_name, const char* bucket_name);

/**
 * @brief Uploads a photo to AWS S3 using a presigned URL
 * 
 * This function performs an HTTP PUT request to upload image data to S3
 * using a presigned URL. The image data is transmitted in binary format.
 * 
 * @param uri The presigned URL obtained from getPresignedUrl()
 * @param buffer Pointer to the image data buffer to upload
 * @param image_size Size of the image data in bytes
 * @return true Upload was successful
 * @return false Upload failed or invalid parameters
 * 
 * @note The function expects the buffer to contain valid image data
 * @warning Ensure the buffer is valid and image_size matches the actual buffer size
 */
bool uploadPhotoToS3(char* uri, uint8_t* buffer, size_t image_size);
bool uploadPhotoToEdge(const char* targetUrl, uint8_t* imageBuffer, size_t image_size);

#endif