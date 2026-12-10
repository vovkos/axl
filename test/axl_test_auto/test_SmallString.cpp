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
	AXL_TEST_ASSERT(sizeof(sl::SmallString) <= 256);
	AXL_TEST_ASSERT(sizeof(sl::SmallString_w) <= 256);
	AXL_TEST_ASSERT(sizeof(sl::SmallString_utf32) <= 256);

	size_t length;
	sl::SmallStringBase<char, 16> string;
	AXL_TEST_ASSERT(string.getBuffer(&length) && length == 16);
	AXL_TEST_ASSERT(isInside(string.cp(), string));

	string = "0123456789abcdef";
	AXL_TEST_ASSERT(string.getLength() == 16 && isInside(string.cp(), string));

	string += "g"; // grows to the heap
	AXL_TEST_ASSERT(string == "0123456789abcdefg" && !isInside(string.cp(), string));

	// copies never share the inline buffer

	sl::SmallString hello = "hello";
	sl::SmallString hello2 = hello;
	AXL_TEST_ASSERT(hello2 == "hello" && isInside(hello2.cp(), hello2));

	sl::String heap = hello;
	AXL_TEST_ASSERT(heap == "hello" && heap.cp() != hello.cp());

	// moving out of the inline buffer copies

	sl::String moved = std::move(hello2);
	AXL_TEST_ASSERT(moved == "hello" && hello2.isEmpty());

	// moving from a heap string takes it over

	const char* p = heap.cp();
	sl::SmallString stolen = std::move(heap);
	AXL_TEST_ASSERT(stolen.cp() == p && heap.isEmpty());

	// conversions

	sl::SmallString_w string_w = sl::StringRef("abc");
	AXL_TEST_ASSERT(string_w == L"abc" && isInside(string_w.cp(), string_w));

	string_w = hello;
	AXL_TEST_ASSERT(string_w == L"hello");
}

//..............................................................................

AXL_TEST_ADD("test_SmallString", run)

}
