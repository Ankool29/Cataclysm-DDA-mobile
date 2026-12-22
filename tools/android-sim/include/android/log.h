#pragma once
#include <cstdio>
#define ANDROID_LOG_DEBUG 3
#define ANDROID_LOG_INFO 4
#define ANDROID_LOG_WARN 5
#define ANDROID_LOG_ERROR 6
#define ANDROID_LOG_FATAL 7
#define ANDROID_LOG_VERBOSE 2
static inline int __android_log_write( int, const char *, const char *m ) { static FILE *f = fopen( "/tmp/adb.log", "w" ); fprintf( f, "%s\n", m ); return fflush( f ); }
#define __android_log_print( p, t, ... ) ((void)0)
