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

#define _AXL_SL_SMALLSTRING_H

#include "axl_sl_String.h"

namespace axl {
namespace sl {

//..............................................................................

// default inline length: the whole sl::SmallStringBase fits in 256 bytes

template <typename T>
struct SmallStringDefaultLength {
	enum {
		Length = (256 - sizeof(StringBase<T>) - sizeof(rc::BufHdr)) / sizeof(T) - 1
	};
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

// sl::StringBase starting in an inline buffer of N code units (not counting the terminator)
// copies and moves out of the inline buffer copy the contents, never share the buffer

template <
	typename T,
	size_t N = SmallStringDefaultLength<T>::Length,
	typename Details0 = StringDetailsBase<T>
>
class SmallStringBase: public StringBase<T, Details0> {
public:
	typedef StringBase<T, Details0> String;
	typedef typename String::StringRef StringRef;
	typedef typename String::StringRef2 StringRef2;
	typedef typename String::StringRef3 StringRef3;
	typedef typename String::C C;

protected:
	alignas(rc::BufHdr) char m_buffer[sizeof(rc::BufHdr) + (N + 1) * sizeof(C)]; // hdr + N code units + 0

public:
	SmallStringBase() {
		initBuffer();
	}

	SmallStringBase(const SmallStringBase& src) {
		initBuffer();
		this->copy(src);
	}

	SmallStringBase(const StringRef& src) {
		initBuffer();
		this->copy(src);
	}

	SmallStringBase(const StringRef2& src) {
		initBuffer();
		this->copy(src);
	}

	SmallStringBase(const StringRef3& src) {
		initBuffer();
		this->copy(src);
	}

	SmallStringBase(SmallStringBase&& src) {
		initBuffer();
		this->move(std::move(src));
	}

	SmallStringBase(StringRef&& src) {
		initBuffer();
		this->move(std::move(src));
	}

	SmallStringBase(
		const C* p,
		size_t length = -1
	) {
		initBuffer();
		this->copy(p, length);
	}

	~SmallStringBase() {
		this->release(); // drop the in-place hdr while m_buffer is alive (MSan use-after-dtor)
	}

	using String::operator =;

	SmallStringBase&
	operator = (const SmallStringBase& src) {
		this->copy(src);
		return *this;
	}

	SmallStringBase&
	operator = (SmallStringBase&& src) {
		this->move(std::move(src));
		return *this;
	}

protected:
	void
	initBuffer() {
		this->setBuffer(mem::StorageKind_Transient, m_buffer, sizeof(m_buffer));
	}
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

typedef SmallStringBase<char>    SmallString;
typedef SmallStringBase<wchar_t> SmallString_w;
typedef SmallStringBase<utf8_t>  SmallString_utf8;
typedef SmallStringBase<utf16_t> SmallString_utf16;
typedef SmallStringBase<utf32_t> SmallString_utf32;

//..............................................................................

} // namespace sl
} // namespace axl
