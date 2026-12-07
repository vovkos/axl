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

#define _AXL_SL_RE2CONVERSIONS_H

#ifndef RE2_STRINGPIECE_H_
#	error include <re2/stringpiece.h> before axl_sl_Re2Conversions.h
#endif

#include "axl_sl_String.h"

//..............................................................................

AXL_SELECT_ANY struct ToRe2 {} toRe2;

inline
re2::StringPiece
operator >> (
	const axl::sl::StringRef& string,
	ToRe2
) {
	return re2::StringPiece(string.cp(), string.getLength());
}

inline
axl::sl::StringRef
operator >> (
	const re2::StringPiece& string,
	ToAxl
) {
	return axl::sl::StringRef(string.data(), string.length());
}

//..............................................................................
