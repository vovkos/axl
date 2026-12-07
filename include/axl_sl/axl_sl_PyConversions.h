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

#define _AXL_SL_PYCONVERSIONS_H

#ifndef _AXL_PY_UNICODE_H
#	error include axl_py_Unicode.h before axl_sl_PyConversions.h
#endif

#include "axl_sl_String.h"

//..............................................................................

AXL_SELECT_ANY struct ToPy {} toPy;

inline
axl::sl::StringRef
operator >> (
	const axl::py::Unicode& string,
	ToAxl
) {
	if (!string)
		return axl::sl::StringRef();
	else if (string.isNone())
		return axl::sl::StringRef("None", lengthof("None"));
	else
		return string.getUtf8();
}

inline
axl::py::Unicode
operator >> (
	const axl::sl::StringRef& string,
	ToPy
) {
	return axl::py::Unicode::fromString(string);
}

inline
axl::py::Unicode
operator >> (
	const axl::sl::StringRef_w& string,
	ToPy
) {
	return axl::py::Unicode::fromString(string);
}

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

#ifdef QSTRING_H
#	include "axl_sl_QtConversions.h"

inline
QString
operator >> (
	const axl::py::Unicode& string,
	ToQt
) {
	if (!string)
		return QString();
	else if (string.isNone())
		return QSTR("None");
	else
		return string.getUtf8() >> toQt;
}

inline
axl::py::Unicode
operator >> (
	const QString& string,
	ToPy
) {
	QByteArray utf8 = string.toUtf8();
	return axl::py::Unicode::fromString(axl::sl::StringRef(utf8.data(), utf8.length()));
}

#endif

//..............................................................................
