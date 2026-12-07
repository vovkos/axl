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

#define _AXL_SL_QTCONVERSIONS_H

#include "axl_g_Pch.h"

//..............................................................................

AXL_SELECT_ANY struct ToQt {} toQt;

#ifdef QSTRING_H
#	include "axl_sl_String.h"

#	define QSTR(s) QStringLiteral(s)
#	define QSTR_DECL(name, s) static const QString& name = QStringLiteral(s);


AXL_SELECT_ANY struct ToQtLatin1 {} toQtLatin1;

inline
QString
operator >> (
	const axl::sl::StringRef_utf8& string,
	ToQt
) {
	return QString::fromUtf8(string.cp(), string.getLength());
}

inline
QString
operator >> (
	const axl::sl::StringRef_utf8& string,
	ToQtLatin1
) {
	return QString::fromLatin1(string.cp(), string.getLength());
}

inline
QString
operator >> (
	const axl::sl::StringRef_utf16& string,
	ToQt
) {
	return QString::fromUtf16((ushort*)string.cp(), string.getLength());
}

inline
QString
operator >> (
	const axl::sl::StringRef_utf32& string,
	ToQt
) {
	return QString::fromUcs4((uint*)string.cp(), string.getLength());
}

inline
axl::sl::String
operator >> (
	const QString& string,
	ToAxl
) {
	ASSERT(sizeof(QChar) == sizeof(utf16_t));
	return axl::sl::String((const utf16_t*)string.constData(), string.length());
}

#endif

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

#ifdef QBYTEARRAY_H
#	include "axl_sl_Array.h"

inline
QByteArray
operator >> (
	const axl::sl::ArrayRef<char>& array,
	ToQt
) {
	return QByteArray(array.cp(), array.getCount());
}

inline
QByteArray
operator >> (
	const axl::sl::ArrayRef<uchar_t>& array,
	ToQt
) {
	return QByteArray((char*)array.cp(), array.getCount());
}

// the result references the QByteArray buffer -- must not outlive it

inline
axl::sl::StringRef
operator >> (
	const QByteArray& string,
	ToAxl
) {
	return axl::sl::StringRef(string.constBegin(), string.length());
}

#endif

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

#ifdef QUUID_H
#	include "axl_sl_Guid.h"

inline
QUuid
operator >> (
	const axl::sl::Guid& guid,
	ToQt
) {
	ASSERT(sizeof(QUuid) == sizeof(axl::sl::Guid));
	return *(QUuid*)&guid;
}

#endif

//..............................................................................
