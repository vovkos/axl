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

#include "pch.h"

namespace {

//..............................................................................

template <typename T>
bool
isInside(
	const void* p,
	const T& object
) {
	return p >= &object && p < &object + 1;
}

void
run() {
	sl::SmallBitMap<> bitMap;
	AXL_TEST_ASSERT(bitMap.isNull() && isInside(bitMap.cp(), bitMap));

	bitMap.setBitResize(255);
	bitMap.setBitRangeResize(10, 20);
	AXL_TEST_ASSERT(bitMap.getBitCount() == 256 && isInside(bitMap.cp(), bitMap));
	AXL_TEST_ASSERT(bitMap.findBit() == 10 && bitMap.findZeroBit(10) == 20);
	AXL_TEST_ASSERT(bitMap.findBitReverse() == 255);

	bitMap.setBitResize(300); // grows to the heap
	AXL_TEST_ASSERT(!isInside(bitMap.cp(), bitMap));
	AXL_TEST_ASSERT(bitMap.getBit(300) && bitMap.getBit(255) && bitMap.getBit(10));

	// copies are always into own buffer (if fit)

	sl::SmallBitMap<512> bitMap2 = bitMap;
	AXL_TEST_ASSERT(isInside(bitMap2.cp(), bitMap2) && bitMap2 == bitMap);

	sl::SmallBitMap<64> bitMap3(32);
	AXL_TEST_ASSERT(bitMap3.getPageCount() == 1 && isInside(bitMap3.cp(), bitMap3));

	bitMap3 = bitMap2; // doesn't fit, goes to the heap
	AXL_TEST_ASSERT(!isInside(bitMap3.cp(), bitMap3) && bitMap3 == bitMap);

	// moving from a heap bit map steals the buffer

	sl::BitMap heapBitMap;
	heapBitMap.copy(bitMap);
	const size_t* p = heapBitMap.cp();
	sl::SmallBitMap<> stolen = std::move(heapBitMap);
	AXL_TEST_ASSERT(stolen.cp() == p && heapBitMap.isNull());

	// moving from the inline buffer moves the pages

	sl::BitMap moved = std::move(bitMap2);
	AXL_TEST_ASSERT(moved == bitMap && bitMap2.isNull());
}

//..............................................................................

AXL_TEST_ADD("test_SmallBitMap", run)

}
