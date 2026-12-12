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

#define _AXL_SL_ARRAY_H

#include "axl_sl_ArrayDetails.h"
#include "axl_sl_BitIdx.h"

namespace axl {
namespace sl {

template <
	typename T,
	typename Details0
>
class Array;

template <
	typename T,
	typename Details0
>
class RcArrayRef;

template <
	typename T,
	typename Details0
>
class RcArray;

//..............................................................................

// read-only view (pointer + count); never owns the elements

template <
	typename T,
	typename Details0 = ArrayDetails<T>
>
class ArrayRef {
public:
	typedef Details0 Details;
	typedef typename Details::Value Value;
	typedef typename Details::ValueArg ValueArg;

protected:
	T* m_p;
	size_t m_count;

public:
	ArrayRef() {
		m_p = NULL;
		m_count = 0;
	}

	ArrayRef(
		const T* p,
		size_t count
	) {
		m_p = (T*)p;
		m_count = count;
	}

	ArrayRef(
		const T* p,
		const void* end
	) {
		m_p = (T*)p;
		m_count = (const T*)end - p;
	}

	// a view of a temporary array would dangle

	ArrayRef(Array<T, Details0>&& src) = delete;
	ArrayRef(RcArrayRef<T, Details0>&& src) = delete;

	ArrayRef&
	operator = (Array<T, Details0>&& src) = delete;

	ArrayRef&
	operator = (RcArrayRef<T, Details0>&& src) = delete;

	operator const T* () const {
		return m_p;
	}

	const T&
	operator [] (intptr_t i) const {
		ASSERT((size_t)i < m_count);
		return m_p[i];
	}

	const T*
	cp() const {
		return m_p;
	}

	size_t
	getCount() const {
		return m_count;
	}

	bool
	isEmpty() const {
		return m_count == 0;
	}

	const T*
	getEnd() const {
		return m_p + m_count;
	}

	const T&
	getFront() const {
		ASSERT(m_count);
		return m_p[0];
	}

	const T&
	getBack() const {
		ASSERT(m_count);
		return m_p[m_count - 1];
	}

	size_t
	find(ValueArg e) const {
		for (size_t i = 0; i < m_count; i++)
			if (m_p[i] == e)
				return i;

		return -1;
	}

	size_t
	findReverse(ValueArg e) const {
		for (intptr_t i = m_count - 1; i >= 0; i--)
			if (m_p[i] == e)
				return i;

		return -1;
	}
};

//..............................................................................

// owning reallocating buffer; copies are deep, moves steal the buffer
// can start in an external buffer (never freed; left behind on the first growth)

template <
	typename T,
	typename Details0 = ArrayDetails<T>
>
class Array: public ArrayRef<T, Details0> {
	friend class RcArray<T, Details0>; // takes over the buffer

public:
	typedef sl::ArrayRef<T, Details0> ArrayRef;

	typedef typename ArrayRef::Details Details;
	typedef typename ArrayRef::ValueArg ValueArg;
	typedef RvRefArgType<T, ValueArg> RvRefValueArg;
	typedef typename Details::Construct Construct;
	typedef typename Details::ZeroConstruct ZeroConstruct;

protected:
	size_t m_maxCount         : AXL_PTR_BITS - 1;
	size_t m_isExternalBuffer : 1;

public:
	Array() {
		init();
	}

	Array(const Array& src) {
		init();
		copy(src);
	}

	Array(const ArrayRef& src) {
		init();
		copy(src);
	}

	Array(Array&& src) {
		init();
		move(std::move(src));
	}

	explicit Array(size_t count) {
		init();
		setCount(count);
	}

	Array(
		const T* p,
		size_t count
	) {
		init();
		copy(p, count);
	}

	Array(
		const T* p,
		const void* end
	) {
		init();
		copy(p, (T*)end - p);
	}

	Array(
		ValueArg x,
		size_t count
	) {
		init();
		copy(x, count);
	}

	Array(
		mem::StorageKind, // for consistency with sl::String/sl::Buf and overload resolution
		void* p,
		size_t size
	) {
		init();
		setBuffer(p, size);
	}

	~Array() {
		freeBuffer();
	}

	Array&
	operator = (const Array& src) {
		copy(src);
		return *this;
	}

	Array&
	operator = (const ArrayRef& src) {
		copy(src);
		return *this;
	}

	Array&
	operator = (Array&& src) {
		move(std::move(src));
		return *this;
	}

	T&
	operator [] (intptr_t i) {
		ASSERT((size_t)i < this->m_count);
		return this->m_p[i];
	}

	const T&
	operator [] (intptr_t i) const {
		return ArrayRef::operator [] (i);
	}

	T*
	p() {
		return this->m_p;
	}

	const T*
	getEnd() const {
		return ArrayRef::getEnd();
	}

	T*
	getEnd() {
		return this->m_p + this->m_count;
	}

	size_t
	getMaxCount() const {
		return m_maxCount;
	}

	const T&
	getFront() const {
		return ArrayRef::getFront();
	}

	T&
	getFront() {
		ASSERT(this->m_count);
		return this->m_p[0];
	}

	const T&
	getBack() const {
		return ArrayRef::getBack();
	}

	T&
	getBack() {
		ASSERT(this->m_count);
		return this->m_p[this->m_count - 1];
	}

	void
	clear() {
		setCount(0);
	}

	void
	release() {
		freeBuffer();
		init();
	}

	void
	zeroConstruct(
		size_t index,
		size_t count
	) {
		if (index >= this->m_count)
			return;

		if (count == -1 || index + count > this->m_count)
			count = this->m_count - index;

		T* p = this->m_p + index;
		Details::destruct(p, count);
		ZeroConstruct() (p, count);
	}

	void
	zeroConstruct() {
		Details::destruct(this->m_p, this->m_count);
		ZeroConstruct() (this->m_p, this->m_count);
	}

	size_t
	copy(const ArrayRef& src) {
		return &src == this ? this->m_count : copy(src.cp(), src.getCount());
	}

	size_t
	copyReverse(const ArrayRef& src) {
		return copyReverse(src.cp(), src.getCount());
	}

	size_t
	copy(
		const T* p,
		size_t count
	) {
		if (count == 0) {
			clear();
			return 0;
		}

		if (isInsideBuffer(p)) { // a part of our own elements
			ASSERT(p + count <= this->m_p + this->m_count);
			Details::copy(this->m_p, p, count);
			setCount(count);
			return count;
		}

		if (count > m_maxCount)
			clear(); // no need to relocate the old elements

		bool result = setCount(count);
		if (!result)
			return -1;

		Details::copy(this->m_p, p, count);
		return count;
	}

	size_t
	copyReverse(
		const T* p,
		size_t count
	) {
		if (count == 0) {
			clear();
			return 0;
		}

		if (isInsideBuffer(p)) { // a part of our own elements
			ASSERT(p + count <= this->m_p + this->m_count);
			Details::copyReverse(this->m_p, p, count);
			setCount(count);
			return count;
		}

		if (count > m_maxCount)
			clear(); // no need to relocate the old elements

		bool result = setCount(count);
		if (!result)
			return -1;

		Details::copyReverse(this->m_p, p, count);
		return count;
	}

	size_t
	copy(
		ValueArg e,
		size_t count = 1
	) {
		bool result = setCount(count);
		if (!result)
			return -1;

		T* p = this->m_p;
		T* end = p + count;
		for (; p < end; p++)
			*p = e;

		return count;
	}

	size_t
	move(Array&& src) {
		ASSERT(this != &src);

		if (src.m_isExternalBuffer) { // can't steal an external buffer; move the elements
			clear();
			bool result = reserve(src.m_count);
			if (!result)
				return -1;

			Details::constructMove(this->m_p, src.m_p, src.m_count);
			this->m_count = src.m_count;
			src.clear();
			return this->m_count;
		}

		freeBuffer();
		init(src.m_p, src.m_count, src.m_maxCount, false);
		src.init();
		return this->m_count;
	}

	size_t
	appendEmptySpace(size_t count) {
		return insertEmptySpace(-1, count);
	}

	size_t
	appendZeroConstruct(size_t count) {
		return insertZeroConstruct(-1, count);
	}

	size_t
	append(
		const T* p,
		size_t count
	) {
		return insert(-1, p, count);
	}

	size_t
	appendReverse(
		const T* p,
		size_t count
	) {
		return insertReverse(-1, p, count);
	}

	size_t
	append(
		ValueArg e,
		size_t count = 1
	) {
		return insert(-1, e, count);
	}

	template <
		typename V,
		typename = EnableIfRvRef<V, T>
	>
	size_t
	append(V&& e) {
		return insert(-1, std::move(e));
	}

	size_t
	appendMultiply(
		ValueArg e,
		size_t count
	) {
		return insertMultiply(-1, e, count);
	}

	size_t
	append(const ArrayRef& src) {
		return insert(-1, src, src.getCount());
	}

	size_t
	appendReverse(const ArrayRef& src) {
		return insertReverse(-1, src, src.getCount());
	}

	size_t
	insertEmptySpace(
		size_t index,
		size_t count
	) {
		if (count == 0)
			return this->m_count;

		T* dst = insertSpace(index, count);
		return dst ? this->m_count : -1;
	}

	size_t
	insertZeroConstruct(
		size_t index,
		size_t count
	) {
		if (count == 0)
			return this->m_count;

		T* dst = insertSpace(index, count);
		if (!dst)
			return -1;

		Details::destruct(dst, count);
		ZeroConstruct() (dst, count);
		return this->m_count;
	}

	size_t
	insert(
		size_t index,
		const T* p,
		size_t count
	) {
		if (count == 0)
			return this->m_count;

		if (isInsideBuffer(p)) { // insertSpace would shift or relocate the source
			Array tmp(p, count);
			return insert(index, tmp.m_p, count);
		}

		T* dst = insertSpace(index, count);
		if (!dst)
			return -1;

		if (p)
			Details::copy(dst, p, count);

		return this->m_count;
	}

	size_t
	insertReverse(
		size_t index,
		const T* p,
		size_t count
	) {
		if (count == 0)
			return this->m_count;

		if (isInsideBuffer(p)) { // insertSpace would shift or relocate the source
			Array tmp(p, count);
			return insertReverse(index, tmp.m_p, count);
		}

		T* dst = insertSpace(index, count);
		if (!dst)
			return -1;

		if (p)
			Details::copyReverse(dst, p, count);

		return this->m_count;
	}

	size_t
	insert(
		size_t index,
		ValueArg e,
		size_t count = 1
	) {
		if (count == 0)
			return this->m_count;

		T* dst = insertSpace(index, count);
		if (!dst)
			return -1;

		T* end = dst + count;
		for (; dst < end; dst++)
			*dst = e;

		return this->m_count;
	}

	template <
		typename V,
		typename = EnableIfRvRef<V, T>
	>
	size_t
	insert(
		size_t index,
		V&& e
	) {
		T* dst = insertSpace(index, 1);
		if (!dst)
			return -1;

		*dst = std::move(e);
		return this->m_count;
	}

	size_t
	insertMultiply(
		size_t index,
		ValueArg e,
		size_t count
	) {
		if (count == 0)
			return this->m_count;

		T* dst = insertSpace(index, count);
		if (!dst)
			return -1;

		T* end = dst + count;

		for (; dst < end; dst++)
			*dst = e;

		return this->m_count;
	}

	size_t
	insert(
		size_t index,
		const ArrayRef& src
	) {
		return insert(index, src, src.getCount());
	}

	size_t
	insertReverse(
		size_t index,
		const ArrayRef& src
	) {
		return insertReverse(index, src, src.getCount());
	}

	size_t
	remove(
		size_t index,
		size_t count = 1
	) {
		bool result;

		if (count == 0)
			return this->m_count;

		size_t oldCount = this->m_count;
		if (index >= oldCount)
			return this->m_count;

		if (count == -1 || index + count >= oldCount) {
			result = setCount(index);
			return result ? index : -1;
		}

		size_t newCount = oldCount - count;

		T* dst = this->m_p + index;
		Details::move(dst, dst + count, newCount - index);

		result = setCount(newCount);
		return result ? newCount : -1;
	}

	size_t
	removeAll(ValueArg e) {
		return removeAll(0, e);
	}

	size_t
	removeAll(
		size_t startFrom,
		ValueArg e
	) {
		T* dst = this->m_p + startFrom;
		T* end = this->m_p + this->m_count;
		for (; dst < end; dst++)
			if (*dst == e)
				break;

		if (dst >= end)
			return 0;

		T* src = dst + 1;
		for (;;) {
			for (;;) { // skip e
				if (src >= end) {
					setCount(dst - this->m_p);
					return end - dst;
				}

				if (*src != e)
					break;

				src++;
			}

			T* src0 = src++;
			while (src < end && *src != e) // accumulate non-e
				src++;

			size_t count = src - src0;
			Details::move(dst, src0, count);
			dst += count;
		}
	}

	size_t
	pop(size_t count = 1) {
		if (count >= this->m_count)
			count = this->m_count;

		size_t newCount = this->m_count - count;
		bool result = setCount(newCount);
		return result ? newCount : -1;
	}

	T
	getBackAndPop() {
		T e = std::move(getBack());
		pop();
		return e;
	}

	void
	reverse(
		size_t index,
		size_t count
	) {
		if (index >= this->m_count)
			return;

		if (index + count > this->m_count)
			count = this->m_count - index;

		Details::reverse(this->m_p + index, count);
	}

	void
	reverse() {
		Details::reverse(this->m_p, this->m_count);
	}

	void
	reverseFrom(size_t index) {
		if (index < this->m_count)
			Details::reverse(this->m_p + index, this->m_count - index);
	}

	void
	reverseUntil(size_t index) {
		Details::reverse(this->m_p, AXL_MIN(index, this->m_count));
	}

	bool
	reserve(size_t count) {
		if (count <= m_maxCount)
			return true;

		size_t maxCount = getAllocCount<T>(count);
		T* p = (T*)mem::allocate(maxCount * sizeof(T));
		if (!p)
			return false;

		Details::constructMove(p, this->m_p, this->m_count);
		Details::destruct(this->m_p, this->m_count);

		if (!m_isExternalBuffer)
			mem::deallocate(this->m_p);

		this->m_p = p;
		m_maxCount = maxCount;
		m_isExternalBuffer = false;
		return true;
	}

	bool
	setCount(size_t count) {
		return setCountImpl<Construct>(count);
	}

	bool
	setCountZeroConstruct(size_t count) {
		return setCountImpl<ZeroConstruct>(count);
	}

	size_t
	ensureCount(size_t count) {
		if (this->m_count < count)
			setCount(count);

		return this->m_count;
	}

	size_t
	ensureCountZeroConstruct(size_t count) {
		if (this->m_count < count)
			setCountZeroConstruct(count);

		return this->m_count;
	}

	size_t
	setBuffer(
		void* p,
		size_t size
	) {
		ASSERT(size >= sizeof(T));

		freeBuffer();
		init((T*)p, 0, size / sizeof(T), true);
		return m_maxCount;
	}

protected:
	void
	init() {
		init(NULL, 0, 0, false);
	}

	void
	init(
		T* p,
		size_t count,
		size_t maxCount,
		bool isExternalBuffer
	) {
		this->m_p = p;
		this->m_count = count;
		m_maxCount = maxCount;
		m_isExternalBuffer = isExternalBuffer;
	}

	void
	freeBuffer() {
		Details::destruct(this->m_p, this->m_count);
		if (!m_isExternalBuffer && this->m_p)
			mem::deallocate(this->m_p);
	}

	bool
	isInsideBuffer(const T* p) const {
		return p >= this->m_p && p < this->m_p + m_maxCount;
	}

	T*
	insertSpace(
		size_t index,
		size_t count
	) {
		size_t oldCount = this->m_count;
		bool result = setCount(this->m_count + count);
		if (!result)
			return NULL;

		if (index > oldCount)
			index = oldCount;

		T* dst = this->m_p + index;

		if (count && index < oldCount)
			Details::move(dst + count, dst, oldCount - index);

		return dst;
	}

	template <typename Construct>
	bool
	setCountImpl(size_t count) {
		if (count <= this->m_count) {
			Details::destruct(this->m_p + count, this->m_count - count);
			this->m_count = count;
			return true;
		}

		bool result = reserve(count);
		if (!result)
			return false;

		Construct() (this->m_p + this->m_count, count - this->m_count);
		this->m_count = count;
		return true;
	}
};

//..............................................................................

} // namespace sl
} // namespace axl
