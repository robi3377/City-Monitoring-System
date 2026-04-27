#ifndef REPORT_H
#define REPORT_H

#include <time.h>

#define INSPECTOR_LEN  64
#define CATEGORY_LEN   32
#define DESC_LEN       256

typedef struct {
    int    id;
    char   inspector[INSPECTOR_LEN];
    double latitude;
    double longitude;
    char   category[CATEGORY_LEN];
    int    severity;      /* 1=minor, 2=moderate, 3=critical */
    time_t timestamp;
    char   description[DESC_LEN];
} Report;

#endif
