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

struct Tracked {
	static int m_liveCount;
	int m_value;

	Tracked(int value = 0) {
		m_value = value;
		m_liveCount++;
	}

	Tracked(const Tracked& src) {
		m_value = src.m_value;
		m_liveCount++;
	}

	~Tracked() {
		m_liveCount--;
	}
};

int Tracked::m_liveCount = 0;

struct alignas(16) Aligned {
	char m_c;
};

template <typename T>
bool
isInside(
	const void* p,
	const T& object
) {
	return p >= &object && p < &object + 1;
}

void
run_Simple() {
	AXL_TEST_ASSERT(sizeof(sl::SmallArray<char>) == 256);
	AXL_TEST_ASSERT(sizeof(sl::SmallArray<int>) <= 256);
	AXL_TEST_ASSERT(sizeof(sl::SmallArray<Aligned>) <= 256);

	sl::SmallArray<char> chars;
	AXL_TEST_ASSERT(chars.getMaxCount() == 256 - sizeof(sl::Array<char>));

	sl::SmallArray<Aligned> aligned;
	AXL_TEST_ASSERT(((uintptr_t)aligned.cp() & 15) == 0);
	AXL_TEST_ASSERT(isInside(aligned.cp(), aligned));

	sl::SmallArray<int, 4> array;
	AXL_TEST_ASSERT(array.getMaxCount() == 4);

	for (int i = 0; i < 4; i++)
		array.append(i);

	AXL_TEST_ASSERT(isInside(array.cp(), array));

	array.append(4); // grows to the heap
	AXL_TEST_ASSERT(!isInside(array.cp(), array));
	AXL_TEST_ASSERT(array.getCount() == 5 && array[4] == 4);

	// copies are always into own buffer

	sl::SmallArray<int, 8> copy = array;
	AXL_TEST_ASSERT(isInside(copy.cp(), copy));
	AXL_TEST_ASSERT(copy.getCount() == 5 && copy[4] == 4);

	sl::Array<int> heapArray;
	heapArray.copy(copy);
	copy = heapArray;
	AXL_TEST_ASSERT(isInside(copy.cp(), copy));

	// moving from a heap array steals the buffer

	const int* p = heapArray.cp();
	sl::SmallArray<int, 8> stolen = std::move(heapArray);
	AXL_TEST_ASSERT(stolen.cp() == p && heapArray.isEmpty());

	// moving from the inline buffer moves the elements

	sl::Array<int> moved = std::move(copy);
	AXL_TEST_ASSERT(moved.getCount() == 5 && moved[4] == 4);
	AXL_TEST_ASSERT(copy.isEmpty() && isInside(copy.cp(), copy));

	// released: no inline buffer any more, but still usable

	copy.release();
	copy.append(10);
	AXL_TEST_ASSERT(copy.getCount() == 1 && copy[0] == 10);
}

void
run_Destructible() {
	{
		sl::SmallArray<Tracked, 4> array;
		for (int i = 0; i < 3; i++)
			array.append(Tracked(i));

		AXL_TEST_ASSERT(Tracked::m_liveCount == 3);

		sl::SmallArray<Tracked, 4> array2 = std::move(array);
		AXL_TEST_ASSERT(Tracked::m_liveCount == 3);
		AXL_TEST_ASSERT(isInside(array2.cp(), array2));
		AXL_TEST_ASSERT(array.isEmpty() && array2[2].m_value == 2);

		sl::SmallArray<Tracked, 2> array3 = array2; // doesn't fit, goes to the heap
		AXL_TEST_ASSERT(Tracked::m_liveCount == 6);
		AXL_TEST_ASSERT(!isInside(array3.cp(), array3));

		array = array3;
		AXL_TEST_ASSERT(Tracked::m_liveCount == 9);
	}

	AXL_TEST_ASSERT(Tracked::m_liveCount == 0);
}

//..............................................................................

void
run() {
	run_Simple();
	run_Destructible();
}

AXL_TEST_ADD("test_SmallArray", run)

}
