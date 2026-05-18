#ifndef UTILS_H
#define UTILS_H

#include <stddef.h>

void  utils_log_error(const char *fmt, ...);
void  utils_log_info(const char *fmt, ...);
char *utils_strdup_safe(const char *src);
void  utils_rtrim(char *s);

#endif
