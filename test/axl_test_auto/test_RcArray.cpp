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

size_t
takeRef(const sl::RcArrayRef<int>& ref) {
	sl::RcArray<int> keep = ref; // shares or copies
	return keep.getCount();
}

void
run_Simple() {
	sl::Array<int> array;
	for (int i = 0; i < 10; i++)
		array.append(i);

	const int* p = array.cp();

	// freeze from a heap array: takes over the buffer

	sl::RcArray<int> rcArray = std::move(array);
	AXL_TEST_ASSERT(array.isEmpty());
	AXL_TEST_ASSERT(rcArray.cp() == p);
	AXL_TEST_ASSERT(rcArray.getCount() == 10);
	AXL_TEST_ASSERT(rcArray.getRefCount()->getRefCount() == 1);

	// share

	sl::RcArray<int> rcArray2 = rcArray;
	AXL_TEST_ASSERT(rcArray2.cp() == p);
	AXL_TEST_ASSERT(rcArray.getRefCount()->getRefCount() == 2);

	sl::RcArrayRef<int> ref = rcArray2;
	AXL_TEST_ASSERT(rcArray.getRefCount()->getRefCount() == 3);

	sl::RcArray<int> rcArray3 = ref; // shares
	AXL_TEST_ASSERT(rcArray3.cp() == p);
	AXL_TEST_ASSERT(rcArray.getRefCount()->getRefCount() == 4);

	rcArray3.clear();
	ref.release();
	AXL_TEST_ASSERT(rcArray.getRefCount()->getRefCount() == 2);

	// views of non-rc arrays don't own and get copied by sl::RcArray

	sl::Array<int> array2;
	array2.copy(rcArray);
	sl::RcArrayRef<int> view = array2;
	AXL_TEST_ASSERT(!view.getRefCount() && view.cp() == array2.cp());

	sl::RcArray<int> copy = view;
	AXL_TEST_ASSERT(copy.getRefCount() && copy.cp() != array2.cp());
	AXL_TEST_ASSERT(copy.getCount() == 10 && copy[9] == 9);

	AXL_TEST_ASSERT(takeRef(rcArray) == 10);
	AXL_TEST_ASSERT(takeRef(array2) == 10);
	AXL_TEST_ASSERT(rcArray.getRefCount()->getRefCount() == 2);

	// freeze from an external buffer: moves the elements

	int buffer[16];
	sl::Array<int> array3(mem::StorageKind_Transient, buffer, sizeof(buffer));
	array3.append(100);
	array3.append(200);

	sl::RcArray<int> rcArray4 = std::move(array3);
	AXL_TEST_ASSERT(rcArray4.cp() != buffer);
	AXL_TEST_ASSERT(rcArray4.getCount() == 2 && rcArray4[1] == 200);
	AXL_TEST_ASSERT(array3.isEmpty());

	// self-assignment

	rcArray = rcArray2;
	AXL_TEST_ASSERT(rcArray.cp() == p);
	AXL_TEST_ASSERT(rcArray.getRefCount()->getRefCount() == 2);

	// copy from own elements

	rcArray2 = sl::ArrayRef<int>(rcArray2.cp() + 5, 5);
	AXL_TEST_ASSERT(rcArray2.getCount() == 5 && rcArray2[0] == 5);
	AXL_TEST_ASSERT(rcArray.getRefCount()->getRefCount() == 1);
}

void
run_Destructible() {
	{
		sl::Array<Tracked> array;
		for (int i = 0; i < 5; i++)
			array.append(Tracked(i));

		AXL_TEST_ASSERT(Tracked::m_liveCount == 5);

		sl::RcArray<Tracked> frozen = std::move(array);
		AXL_TEST_ASSERT(Tracked::m_liveCount == 5);

		sl::RcArray<Tracked> copy = sl::ArrayRef<Tracked>(frozen);
		AXL_TEST_ASSERT(Tracked::m_liveCount == 10);
		AXL_TEST_ASSERT(copy[4].m_value == 4);

		sl::RcArray<Tracked> shared = copy;
		copy.clear();
		AXL_TEST_ASSERT(Tracked::m_liveCount == 10);

		shared.clear();
		AXL_TEST_ASSERT(Tracked::m_liveCount == 5);
	}

	AXL_TEST_ASSERT(Tracked::m_liveCount == 0);

	{
		sl::RcArray<sl::String> strings;
		sl::String buffer[] = { "alpha", "beta", "gamma" };
		strings.copy(buffer, countof(buffer));

		sl::RcArrayRef<sl::String> ref = strings;
		strings.clear();
		AXL_TEST_ASSERT(ref.getCount() == 3 && ref[2] == "gamma");
	}
}

//..............................................................................

void
run() {
	run_Simple();
	run_Destructible();
}

AXL_TEST_ADD("test_RcArray", run)

}
