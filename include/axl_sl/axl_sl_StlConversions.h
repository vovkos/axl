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

#define _AXL_SL_STLCONVERSIONS_H

#include <string>
#include "axl_sl_String.h"

//..............................................................................

AXL_SELECT_ANY struct ToStl {} toStl;

inline
std::string
operator >> (
	const axl::sl::StringRef& string,
	ToStl
) {
	return std::string(string.cp(), string.getLength());
}

// the result references the std::string buffer -- must not outlive it

inline
axl::sl::StringRef
operator >> (
	const std::string& string,
	ToAxl
) {
	return axl::sl::StringRef(string.data(), string.length());
}

//..............................................................................
