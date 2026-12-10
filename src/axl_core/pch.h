//..............................................................................
//
//  This file is part of the AXL library.
//
//  AXL is distributed under the MIT license.
//  For details see accompanying license.txt file,
//  the public copy of which is also available at:
//  http://tibbo.com/downloads/archive/axl/license.txt
//
//..............................................................................

#pragma once

#include "axl_g_Pch.h"
#include "axl_sl_SmallArray.h"
#include "axl_sl_SmallString.h"

#if (_AXL_OS_WIN)
#	include "axl_sys_win_SetupApiPch.h"
#	include "axl_sys_win_CfgMgrPch.h"
#	include <sddl.h>
#	include <wintrust.h>
#	include <wincrypt.h>
#	include <softpub.h>
#elif (_AXL_OS_DARWIN)
#	include <mach/mach.h>
#	include <mach/mach_time.h>
#	include <CoreFoundation/CoreFoundation.h>
#	include <IOKit/IOBSD.h>
#	include <IOKit/IOKitLib.h>
#	include <IOKit/serial/IOSerialKeys.h>
#	include <IOKit/serial/ioss.h>
#endif
