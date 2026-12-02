//============ Copyright (c) Valve Corporation, All rights reserved. ============
#pragma once

#include <string>
// define DRIVER_LOG_USE_STDOUT to build without OpenVR
#ifndef DRIVER_LOG_USE_STDOUT
#include <openvr_driver.h>
#endif

extern void DriverLog( const char *pchFormat, ... );

extern void DebugDriverLog( const char *pchFormat, ... );

extern void DriverLogString( const char *buf );