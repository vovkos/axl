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

#define _AXL_SL_SMALLBITMAP_H

#include "axl_sl_BitMap.h"

namespace axl {
namespace sl {

//..............................................................................

// sl::BitMap starting in an inline buffer of N bits (rounded up to whole pages)

template <size_t N = 256>
class SmallBitMap: public BitMap {
public:
	enum {
		PageCount = (N + AXL_PTR_BITS - 1) / AXL_PTR_BITS
	};

protected:
	size_t m_buffer[PageCount];

public:
	SmallBitMap() {
		initBuffer();
	}

	SmallBitMap(size_t bitCount) {
		initBuffer();
		setBitCount(bitCount);
	}

	SmallBitMap(const SmallBitMap& src) {
		initBuffer();
		copy(src);
	}

	SmallBitMap(const BitMap& src) {
		initBuffer();
		copy(src);
	}

	SmallBitMap(SmallBitMap&& src) {
		initBuffer();
		move(std::move(src));
	}

	SmallBitMap(BitMap&& src) {
		initBuffer();
		move(std::move(src));
	}

	using BitMap::operator =;

	SmallBitMap&
	operator = (const SmallBitMap& src) {
		copy(src);
		return *this;
	}

	SmallBitMap&
	operator = (SmallBitMap&& src) {
		move(std::move(src));
		return *this;
	}

protected:
	void
	initBuffer() {
		m_map.setBuffer(m_buffer, sizeof(m_buffer));
	}
};

//..............................................................................

} // namespace sl
} // namespace axl
