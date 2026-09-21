/**
 * http_api.h - REST 服务（libmicrohttpd）
 */
#ifndef GEOS_HTTP_API_H
#define GEOS_HTTP_API_H

#include "config.h"

int  http_server_start(const GeosConfig *cfg);
void http_server_stop(void);

#endif
