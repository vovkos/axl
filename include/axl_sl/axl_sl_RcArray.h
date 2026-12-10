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

#define _AXL_SL_RCARRAY_H

#include "axl_sl_Array.h"
#include "axl_rc_New.h"

namespace axl {
namespace sl {

//..............................................................................

// read-only view which can keep the elements alive (if obtained from sl::RcArray)
// never copies the elements: views of sl::ArrayRef/sl::Array don't own anything

template <
	typename T,
	typename Details0 = ArrayDetails<T>
>
class RcArrayRef: public ArrayRef<T, Details0> {
public:
	typedef Details0 Details;
	typedef sl::ArrayRef<T, Details0> ArrayRef;
	typedef sl::Array<T, Details0> Array;

protected:
	struct Hdr: rc::RefCount {
		size_t m_count;

		Hdr(size_t count) {
			m_count = count;
		}

		virtual ~Hdr() {
			Details::destruct((T*)(this + 1), m_count);
		}
	};

	struct DetachedHdr: rc::RefCount {
		T* m_p;
		size_t m_count;

		DetachedHdr(
			T* p,
			size_t count
		) {
			m_p = p;
			m_count = count;
		}

		~DetachedHdr() {
			Details::destruct(m_p, m_count);
			mem::deallocate(m_p);
		}
	};

protected:
	rc::RefCount* m_refCount;

public:
	RcArrayRef() {
		m_refCount = NULL;
	}

	RcArrayRef(const RcArrayRef& src):
		ArrayRef(src) {
		m_refCount = src.m_refCount;
		incRef();
	}

	RcArrayRef(RcArrayRef&& src):
		ArrayRef(src) {
		m_refCount = src.m_refCount;
		src.init();
	}

	RcArrayRef(const ArrayRef& src):
		ArrayRef(src) {
		m_refCount = NULL;
	}

	RcArrayRef(
		const T* p,
		size_t count
	):
		ArrayRef(p, count) {
		m_refCount = NULL;
	}

	RcArrayRef(
		rc::RefCount* refCount,
		const T* p,
		size_t count
	):
		ArrayRef(p, count) {
		m_refCount = refCount;
		incRef();
	}

	// a view of a temporary array would dangle

	RcArrayRef(Array&& src) = delete;

	~RcArrayRef() {
		decRef();
	}

	RcArrayRef&
	operator = (const RcArrayRef& src) {
		setup(src.m_refCount, src.m_p, src.m_count);
		return *this;
	}

	RcArrayRef&
	operator = (RcArrayRef&& src) {
		move(std::move(src));
		return *this;
	}

	RcArrayRef&
	operator = (const ArrayRef& src) {
		setup(NULL, src.cp(), src.getCount());
		return *this;
	}

	RcArrayRef&
	operator = (Array&& src) = delete;

	rc::RefCount*
	getRefCount() const {
		return m_refCount;
	}

	void
	release() {
		decRef();
		init();
	}

protected:
	void
	init() {
		init(NULL, NULL, 0);
	}

	void
	init(
		rc::RefCount* refCount,
		const T* p,
		size_t count
	) {
		m_refCount = refCount;
		this->m_p = (T*)p;
		this->m_count = count;
	}

	void
	incRef() const {
		if (m_refCount)
			m_refCount->incRef();
	}

	void
	decRef() const {
		if (m_refCount)
			m_refCount->decRef();
	}

	void
	setup(
		rc::RefCount* refCount,
		const T* p,
		size_t count
	) {
		if (refCount != m_refCount) {
			if (refCount)
				refCount->incRef();

			decRef();
			m_refCount = refCount;
		}

		this->m_p = (T*)p;
		this->m_count = count;
	}

	void
	move(RcArrayRef&& src) {
		if (&src == this)
			return;

		decRef();
		init(src.m_refCount, src.m_p, src.m_count);
		src.init();
	}
};

//..............................................................................

// immutable ref-counted array; copies of sl::RcArray share the elements
// built from a view (copies the elements) or from a frozen sl::Array (takes over its buffer)

template <
	typename T,
	typename Details0 = ArrayDetails<T>
>
class RcArray: public RcArrayRef<T, Details0> {
public:
	typedef sl::RcArrayRef<T, Details0> RcArrayRef;
	typedef typename RcArrayRef::Details Details;
	typedef typename RcArrayRef::ArrayRef ArrayRef;
	typedef typename RcArrayRef::Array Array;
	typedef typename RcArrayRef::Hdr Hdr;
	typedef typename RcArrayRef::DetachedHdr DetachedHdr;

public:
	RcArray() {}

	RcArray(const RcArray& src):
		RcArrayRef(src) {}

	RcArray(RcArray&& src):
		RcArrayRef(std::move(src)) {}

	RcArray(const RcArrayRef& src) {
		copy(src);
	}

	RcArray(const ArrayRef& src) {
		copy(src);
	}

	RcArray(Array&& src) {
		move(std::move(src));
	}

	RcArray(
		const T* p,
		size_t count
	) {
		copy(p, count);
	}

	RcArray&
	operator = (const RcArray& src) {
		RcArrayRef::operator = (src);
		return *this;
	}

	RcArray&
	operator = (RcArray&& src) {
		RcArrayRef::operator = (std::move(src));
		return *this;
	}

	RcArray&
	operator = (const RcArrayRef& src) {
		copy(src);
		return *this;
	}

	RcArray&
	operator = (const ArrayRef& src) {
		copy(src);
		return *this;
	}

	RcArray&
	operator = (Array&& src) {
		move(std::move(src));
		return *this;
	}

	void
	clear() {
		this->release();
	}

	// shares the elements of ref-counted views; copies otherwise

	size_t
	copy(const RcArrayRef& src) {
		if (!src.getRefCount())
			return copy(src.cp(), src.getCount());

		this->setup(src.getRefCount(), src.cp(), src.getCount());
		return this->m_count;
	}

	size_t
	copy(const ArrayRef& src) {
		return copy(src.cp(), src.getCount());
	}

	size_t
	move(Array&& src) {
		size_t count = src.m_count;
		if (!count) {
			this->release();
			return 0;
		}

		if (src.m_isExternalBuffer) {
			Hdr* hdr = AXL_RC_NEW_ARGS_EXTRA(Hdr, (count), count * sizeof(T));
			if (!hdr)
				return -1;

			T* p = (T*)(hdr + 1);
			Details::constructMove(p, src.m_p, count);
			this->setup(hdr, p, count);
			src.clear();
		} else {
			DetachedHdr* hdr = AXL_RC_NEW_ARGS(DetachedHdr, (src.m_p, count));
			if (!hdr)
				return -1;

			this->setup(hdr, src.m_p, count);
			src.init();
		}

		return count;
	}

	size_t
	copy(
		const T* p0,
		size_t count
	) {
		if (!count) {
			this->release();
			return 0;
		}

		Hdr* hdr = AXL_RC_NEW_ARGS_EXTRA(Hdr, (count), count * sizeof(T));
		if (!hdr)
			return -1;

		T* p = (T*)(hdr + 1);
		Details::constructCopy(p, p0, count);
		this->setup(hdr, p, count);
		return count;
	}
};

//..............................................................................

// freezes an sl::Array: takes over its buffer (moves the elements out of external buffers)

template <
	typename T,
	typename Details
>
RcArray<T, Details>
moveToRcArray(Array<T, Details>&& src) {
	return RcArray<T, Details>(std::move(src));
}

//..............................................................................

} // namespace sl
} // namespace axl
