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

#define _AXL_SL_SMALLARRAY_H

#include "axl_sl_Array.h"

namespace axl {
namespace sl {

//..............................................................................

// default inline count: the whole sl::SmallArray fits in 256 bytes

template <typename T>
struct SmallArrayDefaultCount {
	static_assert(sizeof(T) <= 256, "T is too big for the default inline count of sl::SmallArray");

	enum {
		Count = AXL_MAX((256 - sizeof(Array<T>)) / sizeof(T), 1)
	};
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

// sl::Array starting in an inline buffer of N elements
// moving out of the inline buffer moves the elements, not the buffer

template <
	typename T,
	size_t N = SmallArrayDefaultCount<T>::Count,
	typename Details0 = ArrayDetails<T>
>
class SmallArray: public Array<T, Details0> {
public:
	typedef sl::ArrayRef<T, Details0> ArrayRef;
	typedef sl::Array<T, Details0> Array;

protected:
	alignas(T) char m_buffer[N * sizeof(T)];

public:
	SmallArray() {
		initBuffer();
	}

	SmallArray(const SmallArray& src) {
		initBuffer();
		this->copy(src);
	}

	SmallArray(const ArrayRef& src) {
		initBuffer();
		this->copy(src);
	}

	SmallArray(SmallArray&& src) {
		initBuffer();
		this->move(std::move(src));
	}

	SmallArray(Array&& src) {
		initBuffer();
		this->move(std::move(src));
	}

	explicit SmallArray(size_t count) {
		initBuffer();
		this->setCount(count);
	}

	SmallArray(
		const T* p,
		size_t count
	) {
		initBuffer();
		this->copy(p, count);
	}

	~SmallArray() {
		this->clear(); // destruct elements while m_buffer is alive (MSan use-after-dtor)
	}

	using Array::operator =;

	SmallArray&
	operator = (const SmallArray& src) {
		this->copy(src);
		return *this;
	}

	SmallArray&
	operator = (SmallArray&& src) {
		this->move(std::move(src));
		return *this;
	}

protected:
	void
	initBuffer() {
		this->setBuffer(m_buffer, sizeof(m_buffer));
	}
};

//..............................................................................

} // namespace sl
} // namespace axl
