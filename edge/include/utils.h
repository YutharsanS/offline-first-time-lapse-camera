/**
 * @file utils.h
 * @brief Utility macros and helper functions
 */

#ifndef UTILS_H
#define UTILS_H

/**
 * @brief Safe string macro that returns "NULL" for null pointers
 * @param s String pointer to check
 * @return The string if not null, otherwise "NULL"
 */
#define SAFE_STR(s) ((s) ? (s) : "NULL")

#endif