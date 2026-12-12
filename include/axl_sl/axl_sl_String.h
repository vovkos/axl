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

#define _AXL_SL_STRING_H

#include "axl_sl_StringDetails.h"
#include "axl_sl_Hash.h"
#include "axl_rc_Buf.h"

namespace axl {
namespace sl {

template <typename T, typename Details> class StringBase;

//..............................................................................

enum CaseConvertMethod {
	CaseConvertMethod_PerCodePoint = 0, // true UTF conversion (default)
	CaseConvertMethod_PerCodeUnit,      // per-unit tolower/toupper (less precise, but faster)
	CaseConvertMethod_Default = CaseConvertMethod_PerCodePoint
};

//..............................................................................

template <
	typename T,
	typename Details0 = StringDetailsBase<T>
>
class StringRefBase {
public:
	typedef Details0 Details;
	typedef typename Details::Details2 Details2;
	typedef typename Details::Details3 Details3;

	typedef typename Details::C C;
	typedef typename Details::C2 C2;
	typedef typename Details::C3 C3;

	typedef typename Details::Encoding Encoding;
	typedef typename Details2::Encoding Encoding2;
	typedef typename Details3::Encoding Encoding3;

	typedef StringRefBase<C, Details> StringRef;
	typedef StringRefBase<C2, Details2> StringRef2;
	typedef StringRefBase<C3, Details3> StringRef3;

	typedef StringBase<C, Details> String;
	typedef StringBase<C2, Details2> String2;
	typedef StringBase<C3, Details3> String3;

protected:
	mutable rc::BufHdr* m_hdr;
	mutable C* m_p;
	size_t m_length;
	mutable bool m_isNullTerminated;

public:
	StringRefBase() {
		init();
	}

	StringRefBase(const StringRef& src) {
		init(src.m_hdr, src.m_p, src.m_length, src.m_isNullTerminated);
		incRef();
	}

	StringRefBase(StringRef&& src) {
		init(src.m_hdr, src.m_p, src.m_length, src.m_isNullTerminated);
		src.init();
	}

	StringRefBase(const C* p) {
		init(NULL, p, Details::calcLength(p), p != NULL);
	}

	StringRefBase(
		const C* p,
		size_t length,
		bool isNullTerminated = false
	) {
		init(NULL, p, length, isNullTerminated);
	}

	StringRefBase(
		const C* p,
		const void* end,
		bool isNullTerminated = false
	) {
		init(NULL, p, (C*)end - p, isNullTerminated);
	}

	StringRefBase(
		rc::BufHdr* hdr,
		const C* p
	) {
		init(hdr, p, Details::calcLength(p), p != NULL);
		incRef();
	}

	StringRefBase(
		rc::BufHdr* hdr,
		const C* p,
		size_t length,
		bool isNullTerminated = false
	) {
		init(hdr, p, length, isNullTerminated);
		incRef();
	}

	StringRefBase(
		rc::BufHdr* hdr,
		const C* p,
		const void* end,
		bool isNullTerminated = false
	) {
		init(hdr, p, (C*)end - p, isNullTerminated);
		incRef();
	}

	~StringRefBase() {
		decRef();
	}

	StringRefBase&
	operator = (const StringRef& src) {
		setup(src.m_hdr, src.m_p, src.m_length, src.m_isNullTerminated);
		return *this;
	}

	StringRefBase&
	operator = (StringRef&& src) {
		move(std::move(src));
		return *this;
	}

	bool
	operator == (const StringRef& string) const {
		return cmp(string) == 0;
	}

	bool
	operator != (const StringRef& string) const {
		return cmp(string) != 0;
	}

	bool
	operator < (const StringRef& string) const {
		return cmp(string) < 0;
	}

	bool
	operator <= (const StringRef& string) const {
		return cmp(string) <= 0;
	}

	bool
	operator > (const StringRef& string) const {
		return cmp(string) > 0;
	}

	bool
	operator >= (const StringRef& string) const {
		return cmp(string) >= 0;
	}

	bool
	operator == (const C* p) const {
		return cmp(p) == 0;
	}

	bool
	operator != (const C* p) const {
		return cmp(p) != 0;
	}

	bool
	operator < (const C* p) const {
		return cmp(p) < 0;
	}

	bool
	operator <= (const C* p) const {
		return cmp(p) <= 0;
	}

	bool
	operator > (const C* p) const {
		return cmp(p) > 0;
	}

	bool
	operator >= (const C* p) const {
		return cmp(p) >= 0;
	}

	String
	operator + (const StringRef& string) const {
		String result = *this;
		result.append(string);
		return result;
	}

	String
	operator + (const StringRef2& string) const {
		String result = *this;
		result.append(string);
		return result;
	}

	String
	operator + (const StringRef3& string) const {
		String result = *this;
		result.append(string);
		return result;
	}

	String
	operator + (const C* p) const {
		String result = *this;
		result.append(p);
		return result;
	}

	String
	operator + (const C2* p) const {
		String result = *this;
		result.append(p);
		return result;
	}

	String
	operator + (const C3* p) const {
		String result = *this;
		result.append(p);
		return result;
	}

	template <
		typename CP,
		typename = typename std::enable_if<std::is_integral<CP>::value>::type
	>
	String
	operator + (CP c) const {
		String result = *this;
		result.appendCp(c);
		return result;
	}

	const C&
	operator [] (intptr_t i) const {
		ASSERT((size_t)i < m_length);
		return m_p[(size_t)i];
	}

	const C*
	cp() const {
		return m_p;
	}

	const C*
	sz() const {
		return m_length ? ensureNullTerminated() : Details::getEmptyString();
	}

	const C*
	szn() const {
		return m_length ? ensureNullTerminated() : NULL;
	}

	String2
	s2() const {
		return String2(m_p, m_length);
	}

	String3
	s3() const {
		return String3(m_p, m_length);
	}

	size_t
	getLength() const {
		return m_length;
	}

	rc::BufHdr*
	getHdr() const {
		return m_hdr;
	}

	const C*
	getEnd() const {
		return m_p + m_length;
	}

	bool
	isEmpty() const {
		return m_length == 0;
	}

	bool
	isNullTerminated() const {
		return m_isNullTerminated;
	}

	void
	clear() {
		release();
	}

	void
	release() {
		decRef();
		init();
	}

	size_t
	offset(size_t length) {
		if (length > m_length)
			length = m_length;

		m_p += length;
		m_length -= length;
		return m_length;
	}

	int
	cmp(const StringRef& string) const {
		int result = Details::cmp(m_p, string.m_p, AXL_MIN(m_length, string.m_length));
		return
			result ? result :
			m_length < string.m_length ? -1 :
			m_length > string.m_length ? 1 : 0;
	}

	int
	cmpIgnoreCase(
		const StringRef& string,
		CaseConvertMethod method = CaseConvertMethod_Default
	) const {
		return method == CaseConvertMethod_PerCodeUnit ?
			cmpIgnoreCase_pcu(string) :
			cmpIgnoreCase_pcp(string);
	}

	size_t
	hash() const {
		return djb2(m_p, m_length * sizeof(C));
	}

	size_t
	hashIgnoreCase(CaseConvertMethod method = CaseConvertMethod_Default) const {
		return method == CaseConvertMethod_PerCodeUnit ?
			hashIgnoreCase_pcu() :
			hashIgnoreCase_pcp();
	}

	bool
	isEqual(const StringRef& string) const {
		return
			m_length == string.m_length &&
			memcmp(m_p, string.m_p, m_length * sizeof(C)) == 0;
	}

	bool
	isEqualIgnoreCase(
		const StringRef& string,
		CaseConvertMethod method = CaseConvertMethod_Default
	) const {
		return cmpIgnoreCase(string, method) == 0;
	}

	bool
	isPrefix(C c) const {
		return m_length && m_p[0] == c;
	}

	bool
	isPrefix(const StringRef& string) const {
		return
			m_length >= string.m_length &&
			Details::cmp(m_p, string.m_p, string.m_length) == 0;
	}

	bool
	isPrefixIgnoreCase(
		const StringRef& string,
		CaseConvertMethod method = CaseConvertMethod_Default
	) const {
		return
			m_length >= string.m_length &&
			getLeftSubString(string.m_length).isEqualIgnoreCase(string, method);
	}

	bool
	isSuffix(C c) const {
		return m_length && m_p[m_length - 1] == c;
	}

	bool
	isSuffix(const StringRef& string) const {
		return
			m_length >= string.m_length &&
			Details::cmp(m_p + m_length - string.m_length, string.m_p, string.m_length) == 0;
	}

	bool
	isSuffixIgnoreCase(
		const StringRef& string,
		CaseConvertMethod method = CaseConvertMethod_Default
	) const {
		return
			m_length >= string.m_length &&
			getRightSubString(string.m_length).isEqualIgnoreCase(string, method);
	}

	size_t
	find(
		C c,
		size_t index = 0
	) const {
		if (index >= m_length)
			return -1;

		if (index == 0)
			return Details::find(m_p, m_length, c);

		size_t result = Details::find(m_p + index, m_length - index, c);
		return result != -1 ? result + index : -1;
	}

	size_t
	find(
		const StringRef& subString,
		size_t index = 0
	) const {
		if (index >= m_length)
			return -1;

		if (index == 0)
			Details::find(m_p, m_length, subString.m_p, subString.m_length);

		size_t result = Details::find(m_p + index, m_length - index, subString.m_p, subString.m_length);
		return result != -1 ? result + index : -1;
	}

	size_t
	findOneOf(
		const StringRef& charSet,
		size_t index = 0
	) const {
		if (index >= m_length)
			return -1;

		if (index == 0)
			Details::findOneOf(m_p, m_length, charSet.m_p, charSet.m_length);

		size_t result = Details::findOneOf(m_p + index, m_length - index, charSet.m_p, charSet.m_length);
		return result != -1 ? result + index : -1;
	}

	size_t
	findNotOneOf(
		const StringRef& charSet,
		size_t index = 0
	) const {
		if (index >= m_length)
			return -1;

		if (index == 0)
			Details::findNotOneOf(m_p, m_length, charSet.m_p, charSet.m_length);

		size_t result = Details::findNotOneOf(m_p + index, m_length - index, charSet.m_p, charSet.m_length);
		return result != -1 ? result + index : -1;
	}

	size_t
	reverseFind(
		C c,
		size_t index = -1
	) const {
		return index < m_length ?
			Details::reverseFind(m_p, index + 1, c) :
			Details::reverseFind(m_p, m_length, c);
	}

	size_t
	reverseFind(
		const StringRef& subString,
		size_t index = -1
	) const {
		return index < m_length ?
			Details::reverseFind(m_p, index + 1, subString.m_p, subString.m_length) :
			Details::reverseFind(m_p, m_length, subString.m_p, subString.m_length);
	}

	size_t
	reverseFindOneOf(
		const StringRef& charSet,
		size_t index = -1
	) const {
		return index < m_length ?
			Details::reverseFindOneOf(m_p, index + 1, charSet.m_p, charSet.m_length) :
			Details::reverseFindOneOf(m_p, m_length, charSet.m_p, charSet.m_length);
	}

	size_t
	reverseFindNotOneOf(
		const StringRef& charSet,
		size_t index = -1
	) const {
		return index < m_length ?
			Details::reverseFindNotOneOf(m_p, index + 1, charSet.m_p, charSet.m_length) :
			Details::reverseFindNotOneOf(m_p, m_length, charSet.m_p, charSet.m_length);
	}

	StringRef
	getSubString(
		size_t first,
		size_t length = -1
	) const {
		if (first > m_length)
			return StringRef();

		size_t end = length == -1 ? m_length : first + length;
		if (end > m_length)
			end = m_length;

		return StringRef(m_hdr, m_p + first, end - first);
	}

	size_t
	setSubString(
		size_t first,
		size_t length = -1
	) {
		if (first == 0 && length >= m_length)
			return m_length;

		if (first > m_length) {
			m_p += m_length;
			m_length = 0;
			return 0;
		}

		size_t end = length == -1 ? m_length : first + length;
		if (end > m_length)
			end = m_length;

		m_p += first;
		m_length = end - first;
		return m_length;
	}

	StringRef
	getLeftSubString(size_t length) const {
		if (length >= m_length)
			return *this;

		return StringRef(m_hdr, m_p, length);
	}

	size_t
	setLeftSubString(size_t length) {
		if (length >= m_length)
			return m_length;

		m_length = length;
		return length;
	}

	StringRef
	getRightSubString(size_t length) const {
		if (length >= m_length)
			return *this;

		return StringRef(m_hdr, m_p + m_length - length, length);
	}

	size_t
	setRightSubString(size_t length) {
		if (length >= m_length)
			return m_length;

		m_p += m_p + m_length - length;
		m_length = length;
		return length;
	}

	StringRef
	getLeftTrimmedString() const {
		static StringRef whitespace(Details::getWhitespace(), 4);
		size_t i = findNotOneOf(whitespace);
		if (i == -1)
			return StringRef();
		else if (i == 0)
			return *this;
		else
			return StringRef(m_hdr, m_p + i, m_length - i, m_isNullTerminated);
	}

	StringRef
	getRightTimmedString() const {
		static StringRef whitespace(Details::getWhitespace(), 4);
		size_t i = reverseFindNotOneOf(whitespace);
		if (i == -1)
			return StringRef();
		else if (i == m_length - 1)
			return *this;
		else
			return StringRef(m_hdr, m_p, i + 1, false);
	}

	StringRef
	getTrimmedString() const {
		static StringRef whitespace(Details::getWhitespace(), 4);
		size_t i = findNotOneOf(whitespace);
		if (i == -1)
			return StringRef();

		size_t j = reverseFindNotOneOf(whitespace);
		ASSERT(j != -1);

		if (j != m_length - 1)
			return StringRef(m_hdr, m_p + i, j + 1 - i, false);
		else if (i != 0)
			return StringRef(m_hdr, m_p + i, m_length - i, m_isNullTerminated);
		else
			return *this;
	}

	String
	getLowerCaseString(CaseConvertMethod method = CaseConvertMethod_Default) const {
		String string = *this;
		string.makeLowerCase(method);
		return string;
	}

	String
	getUpperCaseString(CaseConvertMethod method = CaseConvertMethod_Default) const {
		String string = *this;
		string.makeUpperCase(method);
		return string;
	}

	String
	getCaseFoldedString(CaseConvertMethod method = CaseConvertMethod_Default) const {
		String string = *this;
		string.makeCaseFolded(method);
		return string;
	}

protected:
	const C*
	ensureNullTerminated() const {
		ASSERT(m_length); // otherwise, shouldn't be here

		if (m_isNullTerminated)
			return m_p;

		if (m_hdr && m_hdr->isInsideBuffer(m_p + m_length) && !m_p[m_length]) {
			m_isNullTerminated = true;
			return m_p;
		}

		decRef();

		String string(*this);
		m_hdr = string.getHdr();
		m_p = (C*)string.sz();
		m_isNullTerminated = true;
		((StringRef*)&string)->m_hdr = NULL;
		return m_p;
	}

	void
	init() {
		init(NULL, NULL, 0, false);
	}

	void
	init(
		rc::BufHdr* hdr,
		const C* p,
		size_t length,
		bool isNullTerminated
	) {
		m_hdr = hdr;
		m_p = (C*)p;
		m_length = length;
		m_isNullTerminated = isNullTerminated;
	}

	void
	incRef() const {
		if (m_hdr)
			m_hdr->incRef();
	}

	void
	decRef() const {
		if (m_hdr)
			m_hdr->decRef();
	}

	void
	move(StringRefBase&& src) {
		rc::BufHdr* hdr = src.m_hdr;
		C* p = src.m_p;
		size_t length = src.m_length;
		bool isNullTerminated = src.m_isNullTerminated;
		src.init();
		attach(hdr, p, length, isNullTerminated);
	}

	void
	attach(
		rc::BufHdr* hdr,
		const C* p,
		size_t length,
		bool isNullTerminated
	) {
		ASSERT(length != -1 && (!isNullTerminated || !p[length]));

		decRef();
		m_hdr = hdr;
		m_p = (C*)p;
		m_length = length;
		m_isNullTerminated = isNullTerminated;
	}

	void
	setup(
		rc::BufHdr* hdr,
		const C* p,
		size_t length,
		bool isNullTerminated
	) {
		ASSERT(length != -1 && (!isNullTerminated || !p[length]));

		if (hdr != m_hdr) {
			if (hdr)
				hdr->incRef();

			decRef();
			m_hdr = hdr;
		}

		m_p = (C*)p;
		m_length = length;
		m_isNullTerminated = isNullTerminated;
	}

	int
	cmpIgnoreCase_pcu(const StringRef& string) const {
		size_t length = AXL_MIN(m_length, string.m_length);

		const C* p1 = m_p;
		const C* p2 = string.m_p;
		const C* end = p1 + length;
		for (; p1 < end; p1++, p2++) {
			C c1 = Details::toLower(*p1);
			C c2 = Details::toLower(*p2);

			if (c1 < c2)
				return -1;
			else if (c1 > c2)
				return 1;
		}

		return
			m_length < string.m_length ? -1 :
			m_length > string.m_length ? 1 : 0;
	}

	int
	cmpIgnoreCase_pcp(const StringRef& string) const {
		typedef enc::Convert<enc::Utf32, Encoding> Convert;
		typedef enc::ConvertResult<utf32_t, C> ConvertResult;

		const C* p1 = m_p;
		const C* end1 = p1 + m_length;
		const C* p2 = string.m_p;
		const C* end2 = p2 + string.m_length;

		while (p1 < end1 && p2 < end2) {
			utf32_t buffer1[64];
			utf32_t buffer2[64];

			ConvertResult result1 = Convert::convert(buffer1, buffer1 + countof(buffer1), p1, end1);
			ConvertResult result2 = Convert::convert(buffer2, buffer2 + countof(buffer2), p2, end2);

			size_t length1 = result1.m_dst - buffer1;
			size_t length2 = result2.m_dst - buffer2;
			size_t length = AXL_MIN(length1, length2);

			for (size_t i = 0; i < length; i++) {
				utf32_t c1 = enc::toCaseFolded(buffer1[i]);
				utf32_t c2 = enc::toCaseFolded(buffer2[i]);

				if (c1 < c2)
					return -1;
				else if (c1 > c2)
					return 1;
			}

			p1 = result1.m_src;
			p2 = result2.m_src;
		}

		return
			p2 < end2 ? -1 :
			p1 < end1 ? 1 : 0;
	}

	size_t
	hashIgnoreCase_pcu() const {
		size_t h = djb2();

		const C* end = m_p + m_length;
		for (const C* p = m_p; p < end; p++) {
			C c = Details::toLower(*p);
			h = djb2(h, &c, sizeof(c));
		}

		return h;
	}

	size_t
	hashIgnoreCase_pcp() const {
		typedef enc::Convert<enc::Utf32, Encoding> Convert;
		typedef enc::ConvertResult<utf32_t, C> ConvertResult;

		size_t h = djb2();
		const C* p = m_p;
		const C* end = m_p + m_length;

		while (p < end) {
			utf32_t buffer[128];
			ConvertResult result = Convert::convert(buffer, buffer + countof(buffer), p, end);
			h = djb2_op(enc::toCaseFolded, h, buffer, result.m_dst - buffer);
			p = result.m_src;
		}

		return h;
	}
};

//..............................................................................

template <
	typename T,
	typename Details0 = StringDetailsBase<T>
>
class StringBase: public StringRefBase<T, Details0> {
public:
	typedef StringRefBase<T, Details0> StringRef;

	typedef typename StringRef::Details Details;
	typedef typename StringRef::Details2 Details2;
	typedef typename StringRef::Details3 Details3;

	typedef typename StringRef::C C;
	typedef typename StringRef::C2 C2;
	typedef typename StringRef::C3 C3;

	typedef typename StringRef::Encoding Encoding;
	typedef typename StringRef::Encoding2 Encoding2;
	typedef typename StringRef::Encoding3 Encoding3;

	typedef typename StringRef::StringRef2 StringRef2;
	typedef typename StringRef::StringRef3 StringRef3;

	// read-write index (with bounds-checking in DEBUG builds)

	class Rwi {
		friend class StringBase;

	protected:
		C* m_p;
#if (_AXL_DEBUG)
		size_t m_length;
#endif

	public:
		Rwi(StringBase& string) {
			m_p = string.p();
#if (_AXL_DEBUG)
			m_length = string.getLength();
#endif
		}

		C& operator [] (size_t i) {
			ASSERT(i < m_length);
			return m_p[i];
		}

		T* p() {
			return m_p;
		}
	};

public:
	StringBase() {}

	StringBase(const StringBase& src) {
		copy(src);
	}

	StringBase(const StringRef& src) {
		copy(src);
	}

	StringBase(StringBase&& src) {
		move(std::move(src));
	}

	StringBase(StringRef&& src) {
		move(std::move(src));
	}

	StringBase(const StringRef2& src) {
		copy(src);
	}

	StringBase(const StringRef3& src) {
		copy(src);
	}

	StringBase(
		const C* p,
		size_t length = -1
	) {
		copy(p, length);
	}

	StringBase(
		const C* p,
		const void* end
	) {
		copy(p, (C*)end - p);
	}

	StringBase(
		const C2* p,
		size_t length = -1
	) {
		copy(p, length);
	}

	StringBase(
		const C2* p,
		const void* end
	) {
		copy(p, (C2*)end - p);
	}

	StringBase(
		const C3* p,
		size_t length = -1
	) {
		copy(p, length);
	}

	StringBase(
		const C3* p,
		const void* end
	) {
		copy(p, (C3*)end - p);
	}

	template <
		typename CP,
		typename = typename std::enable_if<std::is_integral<CP>::value>::type
	>
	StringBase(
		CP x,
		size_t count
	) {
		copyCp(x, count);
	}

	StringBase(
		mem::StorageKind kind,
		void* p,
		size_t size
	) {
		setBuffer(kind, p, size);
	}

	operator const C* () const {
		return sz();
	}

	StringBase&
	operator = (const StringBase& src) {
		copy(src);
		return *this;
	}

	StringBase&
	operator = (const StringRef& src) {
		copy(src);
		return *this;
	}

	StringBase&
	operator = (StringBase&& src) {
		move(std::move(src));
		return *this;
	}

	StringBase&
	operator = (StringRef&& src) {
		move(std::move(src));
		return *this;
	}

	StringBase&
	operator = (const StringRef2& src) {
		copy(src);
		return *this;
	}

	StringBase&
	operator = (const StringRef3& src) {
		copy(src);
		return *this;
	}

	StringBase&
	operator = (const C* p) {
		copy(p, -1);
		return *this;
	}

	StringBase&
	operator = (const C2* p) {
		copy(p, -1);
		return *this;
	}

	StringBase&
	operator = (const C3* p) {
		copy(p, -1);
		return *this;
	}

	StringBase&
	operator += (const StringRef& string) {
		append(string);
		return *this;
	}

	StringBase&
	operator += (const StringRef2& string) {
		append(string);
		return *this;
	}

	StringBase&
	operator += (const StringRef3& string) {
		append(string);
		return *this;
	}

	StringBase&
	operator += (const C* p) {
		append(p, -1);
		return *this;
	}

	StringBase&
	operator += (const C2* p) {
		append(p, -1);
		return *this;
	}

	StringBase&
	operator += (const C3* p) {
		append(p, -1);
		return *this;
	}

	template <
		typename CP,
		typename = typename std::enable_if<std::is_integral<CP>::value>::type
	>
	StringBase&
	operator += (CP x) {
		appendCp(x);
		return *this;
	}

	C*
	p() {
		return ensureExclusive() ? this->m_p : NULL;
	}

	Rwi
	rwi() {
		return Rwi(*this);
	}

	const C*
	sz() const {
		ASSERT(!this->m_length || this->m_isNullTerminated);
		return this->m_length ? this->m_p : Details::getEmptyString();
	}

	const C*
	szn() const {
		ASSERT(!this->m_length || this->m_isNullTerminated);
		return this->m_length ? this->m_p : NULL;
	}

	void
	clear() {
		if (!this->m_hdr) {
			ASSERT(!this->m_length);
			return;
		}

		if (this->m_hdr->getRefCount() != 1) {
			this->release();
			return;
		}

		this->m_p = (C*)(this->m_hdr + 1);
		this->m_p[0] = 0;
		this->m_length = 0;
	}

	size_t
	forceCopy(const StringRef& src) {
		return copy(src.cp(), src.getLength());
	}

	size_t
	copy(const StringRef& src) {
		if (&src == this)
			return this->m_length;

		if (src.isEmpty()) {
			clear();
			return 0;
		}

		rc::BufHdr* hdr = src.getHdr();
		if (!hdr || (hdr->m_flags & rc::BufHdrFlag_Exclusive) || !src.isNullTerminated())
			return copy(src.cp(), src.getLength());

		this->setup(hdr, src.cp(), src.getLength(), src.isNullTerminated());
		return this->m_length;
	}

	size_t
	copy(const StringRef2& src) {
		return copy(src.cp(), src.getLength());
	}

	size_t
	copy(const StringRef3& src) {
		return copy(src.cp(), src.getLength());
	}

	size_t
	copy(
		const C* p,
		size_t length = -1
	) {
		if (p == this->m_p && (length == -1 || length == this->m_length))
			return this->m_length;

		if (length == -1)
			length = Details::calcLength(p);

		if (!length) {
			clear();
			return 0;
		}

		if (this->m_hdr && this->m_hdr->isInsideBuffer(p)) {
			C* end = (C*)this->m_hdr->getEnd();
			ASSERT(p + length <= end);

			this->m_p = (C*)p;
			this->m_length = length;
			this->m_isNullTerminated = p + length < end && !p[length];
			return length;
		}

		if (!createBuffer(length, false))
			return -1;

		Details::copy(this->m_p, p, length);
		return length;
	}

	size_t
	copy(
		const C2* p,
		size_t length = -1
	) {
		if (length == -1)
			length = Details2::calcLength(p);

		if (!length) {
			clear();
			return 0;
		}

		// TODO: remove pre-calculation of required length

		size_t newLength = enc::Convert<Encoding, Encoding2>::calcRequiredLength(p, p + length);
		if (!createBuffer(newLength, false))
			return -1;

		enc::Convert<Encoding, Encoding2>::convert_u(this->m_p, p, p + length);
		return newLength;
	}

	size_t
	copy(
		const C3* p,
		size_t length = -1
	) {
		if (length == -1)
			length = Details3::calcLength(p);

		if (!length) {
			clear();
			return 0;
		}

		// TODO: remove pre-calculation of required length

		size_t newLength = enc::Convert<Encoding, Encoding3>::calcRequiredLength(p, p + length);
		if (!createBuffer(newLength, false))
			return -1;

		enc::Convert<Encoding, Encoding3>::convert_u(this->m_p, p, p + length);
		return newLength;
	}

	size_t
	copyCu(C c) {
		if (!createBuffer(1, false))
			return -1;

		*this->m_p = c;
		return 1;
	}

	size_t
	copyCu(
		C c,
		size_t count
	) {
		if (!count) {
			clear();
			return 0;
		}

		if (!createBuffer(count, false))
			return -1;

		Details::fill(this->m_p, c, count);
		return count;
	}

	template <typename CP>
	size_t
	copyCp(CP x) {
		return copyCp((utf32_t)(typename std::make_unsigned<CP>::type)x);
	}

	size_t
	copyCp(utf32_t x) {
		size_t cpLength = Encoding::Encoder::getEncodeLength(x);
		if (!createBuffer(cpLength, false))
			return -1;

		Encoding::Encoder::encode(this->m_p, x);
		return cpLength;
	}

	template <typename CP>
	size_t
	copyCp(
		CP x,
		size_t count
	) {
		return copyCp((utf32_t)(typename std::make_unsigned<CP>::type)x, count);
	}

	size_t
	copyCp(
		utf32_t x,
		size_t count
	) {
		if (!count) {
			clear();
			return 0;
		}

		C pattern[sizeof(utf32_t) / sizeof(C)];
		C* end = Encoding::Encoder::encode(pattern, x);
		size_t cpLength = end - pattern;
		ASSERT(cpLength <= countof(pattern));

		size_t length = count * cpLength;
		if (!createBuffer(length, false))
			return -1;

		fillWithPattern(this->m_p, pattern, cpLength, count);
		return length;
	}

	size_t
	move(StringRef&& src) {
		ASSERT(this != &src);

		if (src.isEmpty()) {
			clear();
			src.release();
			return 0;
		}

		rc::BufHdr* hdr = src.getHdr();
		if (!hdr || (hdr->m_flags & rc::BufHdrFlag_Exclusive) || !src.isNullTerminated()) {
			copy(src.cp(), src.getLength());
			src.release();
			return this->m_length;
		}

		this->StringRef::move(std::move(src));
		return this->m_length;
	}

	size_t
	append(const StringRef& src) {
		return insert(-1, src);
	}

	size_t
	append(const StringRef2& src) {
		return insert(-1, src);
	}

	size_t
	append(const StringRef3& src) {
		return insert(-1, src);
	}

	size_t
	append(
		const C* p,
		size_t length = -1
	) {
		return insert(-1, p, length);
	}

	size_t
	append(
		const C2* p,
		size_t length = -1
	) {
		return insert(-1, p, length);
	}

	size_t
	append(
		const C3* p,
		size_t length = -1
	) {
		return insert(-1, p, length);
	}

	size_t
	appendCu(C c) {
		return insertCu(-1, c);
	}

	size_t
	appendCu(
		C c,
		size_t count
	) {
		return insertCu(-1, c, count);
	}

	template <typename CP>
	size_t
	appendCp(CP x) {
		return insertCp(-1, x);
	}

	template <typename CP>
	size_t
	appendCp(
		CP x,
		size_t count
	) {
		return insertCp(-1, x, count);
	}

	size_t
	appendNewLine() {
		return insertNewLine(-1);
	}

	size_t
	insert(
		size_t index,
		const StringRef& src
	) {
		return !this->m_length ? copy(src) : insert(index, src.cp(), src.getLength());
	}

	size_t
	insert(
		size_t index,
		const StringRef2& src
	) {
		return insert(index, src.cp(), src.getLength());
	}

	size_t
	insert(
		size_t index,
		const StringRef3& src
	) {
		return insert(index, src.cp(), src.getLength());
	}

	size_t
	insert(
		size_t index,
		const C* p,
		size_t length = -1
	) {
		if (length == -1)
			length = Details::calcLength(p);

		if (length == 0)
			return this->m_length;

		rc::Ptr<void> shadow;
		if (this->m_hdr && this->m_hdr->isInsideBuffer(p))
			shadow = this->m_hdr; // ensure we keep p intact

		C* dst = insertSpace(index, length);
		if (!dst)
			return -1;

		Details::copy(dst, p, length);
		return this->m_length;
	}

	size_t
	insert(
		size_t index,
		const C2* p,
		size_t length = -1
	) {
		if (length == -1)
			length = Details2::calcLength(p);

		if (length == 0)
			return this->m_length;

		size_t insertLength = enc::Convert<Encoding, Encoding2>::calcRequiredLength(p, p + length);
		C* dst = insertSpace(index, insertLength);
		if (!dst)
			return -1;

		enc::Convert<Encoding, Encoding2>::convert_u(dst, p, p + length);
		return this->m_length;
	}

	size_t
	insert(
		size_t index,
		const C3* p,
		size_t length = -1
	) {
		if (length == -1)
			length = Details3::calcLength(p);

		if (length == 0)
			return this->m_length;

		size_t insertLength = enc::Convert<Encoding, Encoding3>::calcRequiredLength(p, p + length);
		C* dst = insertSpace(index, insertLength);
		if (!dst)
			return -1;

		enc::Convert<Encoding, Encoding3>::convert_u(dst, p, p + length);
		return this->m_length;
	}

	size_t
	insertCu(
		size_t index,
		C c
	) {
		C* dst = insertSpace(index, 1);
		if (!dst)
			return -1;

		*dst = c;
		return this->m_length;
	}

	size_t
	insertCu(
		size_t index,
		C c,
		size_t count
	) {
		if (count == 0)
			return this->m_length;

		C* dst = insertSpace(index, count);
		if (!dst)
			return -1;

		Details::fill(dst, c, count);
		return this->m_length;
	}

	template <typename CP>
	size_t
	insertCp(
		size_t index,
		CP x
	) {
		return insertCp(index, (utf32_t)(typename std::make_unsigned<CP>::type)x);
	}

	size_t
	insertCp(
		size_t index,
		utf32_t x
	) {
		size_t cpLength = Encoding::Encoder::getEncodeLength(x);
		C* dst = insertSpace(index, cpLength);
		if (!dst)
			return -1;

		Encoding::Encoder::encode(dst, x);
		return this->m_length;
	}

	template <typename CP>
	size_t
	insertCp(
		size_t index,
		CP x,
		size_t count
	) {
		return insertCp(index, (utf32_t)(typename std::make_unsigned<CP>::type)x, count);
	}

	size_t
	insertCp(
		size_t index,
		utf32_t x,
		size_t count
	) {
		if (count == 0)
			return this->m_length;

		C pattern[sizeof(utf32_t) / sizeof(C)];
		C* end = Encoding::Encoder::encode(pattern, x);
		size_t cpLength = end - pattern;
		ASSERT(cpLength <= countof(pattern));

		size_t insertLength = count * cpLength;
		C* dst = insertSpace(index, count * cpLength);
		if (!dst)
			return -1;

		fillWithPattern(dst, pattern, cpLength, count);
		return this->m_length;
	}

	size_t
	insertNewLine(size_t index) {
#if (_AXL_OS_WIN)
		return insert(index, Details::getCrLf(), 2);
#else
		return insertCu(index, '\n');
#endif
	}

	size_t
	remove(
		size_t index,
		size_t count = 1
	) {
		bool result;

		if (count == 0)
			return this->m_length;

		size_t oldLength = this->m_length;
		if (index >= oldLength)
			return oldLength;
		else if (index == 0)
			if (count >= oldLength) {
				clear();
				return 0;
			} else {
				this->m_p += count;
				this->m_length -= count;
				return this->m_length;
			}

		if (count == -1 || index + count >= oldLength) {
			result = overrideLength(index);
			return result ? index : -1;
		}

		result = ensureExclusive();
		if (!result)
			return -1;

		size_t newLength = oldLength - count;

		T* dst = this->m_p + index;
		Details::copy(dst, dst + count, newLength - index);

		result = overrideLength(newLength);
		return result ? newLength : -1;
	}

	size_t
	removeAll(C c) {
		return removeAll(0, c);
	}

	size_t
	removeAll(
		size_t startFrom,
		C c
	) {
		T* dst = this->m_p + startFrom;
		T* end = this->m_p + this->m_length;
		for (; dst < end; dst++)
			if (*dst == c)
				break;

		if (dst >= end)
			return 0;

		const T* src = dst + 1;
		for (;;) {
			for (;;) { // skip c
				if (src >= end) {
					overrideLength(dst - this->m_p);
					return end - dst;
				}

				if (*src != c)
					break;

				src++;
			}

			const T* src0 = src++;
			while (src < end && *src != c) // accumulate non-c
				src++;

			size_t count = src - src0;
			Details::copy(dst, src0, count);
			dst += count;

		}
	}

	size_t
	trimLeft(const StringRef& charSet) {
		size_t i = this->findNotOneOf(charSet);
		if (i == -1) {
			clear();
			return 0;
		}

		this->m_p += i;
		this->m_length -= i;
		return this->m_length;
	}

	size_t
	trimLeft() {
		static StringRef whitespace(Details::getWhitespace(), 4);
		return trimLeft(whitespace);
	}

	size_t
	trimRight(const StringRef& charSet) {
		size_t i = this->reverseFindNotOneOf(charSet);
		if (i == -1) {
			clear();
			return 0;
		}

		overrideLength(i + 1);
		return this->m_length;
	}

	size_t
	trimRight() {
		static StringRef whitespace(Details::getWhitespace(), 4);
		return trimRight(whitespace);
	}

	size_t
	trim() {
		trimLeft();
		return trimRight();
	}

	size_t
	replace(
		const StringRef& from,
		const StringRef& to
	) {
		return replace(from.cp(), from.getLength(), to.cp(), to.getLength());
	}

	size_t
	replace(
		const C* from,
		size_t fromLength,
		const C* to,
		size_t toLength
	) {
		bool result = ensureExclusive();
		if (!result)
			return -1;

		size_t count = 0;
		size_t offset = 0;

		for (;;) {
			size_t i = Details::find(this->m_p + offset, this->m_length - offset, from, fromLength);
			if (i == -1)
				break;

			i += offset;

			result =
				fromLength < toLength ?	insertSpace(i, toLength - fromLength) != NULL :
				fromLength > toLength ?	remove(i, fromLength - toLength) != -1 :
				true;

			if (!result)
				return -1;

			Details::copy(this->m_p + i, to, toLength);
			offset = i + toLength;
		}

		return count;
	}

	size_t
	replace(
		C from,
		C to
	) {
		bool result = ensureExclusive();
		if (!result)
			return -1;

		size_t count = 0;
		C* p = this->m_p;
		C* end = p + this->m_length;

		for (; p < end; p++)
			if (*p == from)
				*p = to;

		return count;
	}

	size_t
	makeLowerCase(CaseConvertMethod method = CaseConvertMethod_Default) {
		return method == CaseConvertMethod_PerCodeUnit ?
			convertCase_pcu(Details::toLower) :
			convertCase_pcp<enc::ToLowerCase>();
	}

	size_t
	makeUpperCase(CaseConvertMethod method = CaseConvertMethod_Default) {
		return method == CaseConvertMethod_PerCodeUnit ?
			convertCase_pcu(Details::toUpper) :
			convertCase_pcp<enc::ToUpperCase>();
	}

	size_t
	makeCaseFolded(CaseConvertMethod method = CaseConvertMethod_Default) {
		return method == CaseConvertMethod_PerCodeUnit ?
			convertCase_pcu(Details::toLower) :
			convertCase_pcp<enc::ToCaseFolded>();
	}

	size_t
	format_va(
		const C* formatString,
		axl_va_list va
	) {
		size_t length = Details::calcFormatLength_va(formatString, va);
		if (!createBuffer(length, false))
			return -1;

		Details::format_va(this->m_p, length + 1, formatString, va);
		return length;
	}

	size_t
	format(
		const C* formatString,
		...
	) {
		AXL_VA_DECL(va, formatString);
		return format_va(formatString, va);
	}

	size_t
	appendFormat_va(
		const C* formatString,
		axl_va_list va
	) {
		size_t appendLength = Details::calcFormatLength_va(formatString, va);
		size_t oldLength = this->m_length;
		size_t newLength = oldLength + appendLength;
		if (!createBuffer(newLength, true))
			return -1;

		Details::format_va(this->m_p + oldLength, appendLength + 1, formatString, va);
		return newLength;
	}

	size_t
	appendFormat(
		const C* formatString,
		...
	) {
		AXL_VA_DECL(va, formatString);
		return appendFormat_va(formatString, va);
	}

	size_t
	chop(size_t delta) {
		if (this->m_length <= delta) {
			clear();
		} else {
			bool result = overrideLength(this->m_length - delta);
			if (!result)
				return -1;
		}

		return this->m_length;
	}

	bool
	isExclusive() const {
		return !this->m_length || this->m_hdr && this->m_hdr->getRefCount() == 1;
	}

	bool
	ensureExclusive() {
		return isExclusive() ? true : createBuffer(this->m_length, true) != NULL;
	}

	C*
	getBuffer() {
		return ensureExclusive() ? this->m_p : NULL;
	}

	C*
	getBuffer(size_t* length) {
		ASSERT(length);

		C* p = getBuffer();
		if (!p) {
			*length = 0;
			return NULL;
		}

		size_t bufferLength = this->m_hdr->getLeftoverBufferSize(this->m_p) / sizeof(C);
		ASSERT(bufferLength);

		*length = bufferLength - 1;
		return p;
	}

	C*
	createBuffer(
		size_t length,
		bool saveContents = false
	) {
		size_t size = (length + 1) * sizeof(C);
		if (this->m_hdr &&
			this->m_hdr->m_bufferSize >= size &&
			this->m_hdr->getRefCount() == 1
		) {
			if (!this->m_length || !saveContents)
				this->m_p = (C*)(this->m_hdr + 1);
			else if (this->m_hdr->getLeftoverBufferSize(this->m_p) < size) {
				C* p = (C*)(this->m_hdr + 1);
				size_t copyLength = AXL_MIN(length, this->m_length);
				Details::move(p, this->m_p, copyLength);
				this->m_p = p;
			}

			this->m_p[length] = 0;
			this->m_length = length;
			this->m_isNullTerminated = true;
			return this->m_p;
		}

		size_t bufferSize = getAllocCount<C>(length + 1) * sizeof(C);
		rc::Ptr<rc::BufHdr> hdr = AXL_RC_NEW_ARGS_EXTRA(rc::BufHdr, (bufferSize), bufferSize);
		if (!hdr)
			return NULL;

		C* p = (C*)(hdr + 1);

		if (saveContents && this->m_p) {
			size_t copyLength = AXL_MIN(length, this->m_length);
			Details::copy(p, this->m_p, copyLength);
		}

		p[length] = 0; // ensure zero termination

		this->decRef();
		this->m_hdr = hdr.detach();
		this->m_p = p;
		this->m_length = length;
		this->m_isNullTerminated = true;
		return p;
	}

	size_t
	setBuffer(
		mem::StorageKind kind,
		void* p,
		size_t size
	) {
		ASSERT(size >= sizeof(rc::BufHdr) + sizeof(C));

		size_t bufferSize = size - sizeof(rc::BufHdr);
		uint_t flags = kind != mem::StorageKind_Static ? rc::BufHdrFlag_Exclusive : 0;

		rc::Ptr<rc::BufHdr> hdr = AXL_RC_NEW_ARGS_INPLACE(rc::BufHdr, (bufferSize, flags), p, NULL);

		this->decRef();
		this->m_p = (C*)(hdr + 1);
		this->m_hdr = hdr.detach();
		this->m_p[0] = 0;
		this->m_length = 0;
		this->m_isNullTerminated = true;
		return bufferSize / sizeof(C) - 1;
	}

	bool
	reserve(size_t length) {
		size_t oldLength = this->m_length;
		if (!createBuffer(length, true))
			return false;

		ASSERT(this->m_isNullTerminated);
		this->m_length = oldLength; // restore original length
		this->m_p[oldLength] = 0;
		return true;
	}

	size_t
	updateLength() {
		if (!this->m_hdr)
			return 0;

		size_t bufferLength = this->m_hdr->getLeftoverBufferSize(this->m_p) / sizeof(C);
		ASSERT(bufferLength);

		this->m_length = Details::calcLength(this->m_p, bufferLength - 1);
		return this->m_length;
	}

	bool
	overrideLength(size_t length) {
		if (length == this->m_length)
			return true;

		if (!length) {
			clear();
			return true;
		}

		ASSERT(this->m_p && this->m_hdr && this->m_isNullTerminated);
		ASSERT(length < this->m_hdr->getLeftoverBufferSize(this->m_p) / sizeof(C)); // misuse otherwise

		if (!this->m_p[length]) { // already null-terminated
			this->m_length = length;
			return true;
		}

		if (this->m_hdr->getRefCount() == 1) {
			this->m_p[length] = 0;
			this->m_length = length;
			return true;
		}

		return createBuffer(length, true) != NULL;
	}

protected:
	C*
	insertSpace(
		size_t index,
		size_t length
	) {
		size_t oldLength = this->m_length;

		if (!createBuffer(oldLength + length, true))
			return NULL;

		if (index > oldLength)
			index = oldLength;

		C* dst = this->m_p + index;

		if (length && index < oldLength)
			Details::move(dst + length, dst, oldLength - index);

		return dst;
	}

	static
	void
	fillWithPattern(
		C* p,
		const C* pattern,
		size_t patternLength,
		size_t count
	) {
		if (patternLength == 1) {
			Details::fill(p, *pattern, count);
			return;
		}

		C* end = p + count * patternLength;

		for (; p < end; p += patternLength)
			Details::copy(p, pattern, patternLength);
	}

	template <typename CaseOp>
	size_t
	convertCase_pcu(CaseOp op) {
		bool result = ensureExclusive();
		if (!result)
			return -1;

		C* end = this->m_p + this->m_length;
		for (C* p = this->m_p; p < end; p++)
			*p = op(*p);

		return this->m_length;
	}

	template <typename CaseOp>
	size_t
	convertCase_pcp() {
		StringRef src = *this; // save old contents -- can't convert in-place because length can increase

		size_t length = enc::Convert<Encoding, Encoding, CaseOp>::calcRequiredLength(this->m_p, this->m_p + this->m_length);
		C* p = createBuffer(length);
		if (!p)
			return -1;

		enc::Convert<Encoding, Encoding, CaseOp>::convert_u(p, src.cp(), src.getEnd());
		return length;
	}
};

//..............................................................................

typedef StringRefBase<char>    StringRef;
typedef StringRefBase<wchar_t> StringRef_w;
typedef StringRefBase<utf8_t>  StringRef_utf8;
typedef StringRefBase<utf16_t> StringRef_utf16;
typedef StringRefBase<utf32_t> StringRef_utf32;

typedef StringBase<char>    String;
typedef StringBase<wchar_t> String_w;
typedef StringBase<utf8_t>  String_utf8;
typedef StringBase<utf16_t> String_utf16;
typedef StringBase<utf32_t> String_utf32;

// for ?: opposite an lvalue -- both branches lvalues, no copy

extern AXL_SELECT_ANY const StringRef       g_nullStringRef = StringRef();
extern AXL_SELECT_ANY const StringRef_w     g_nullStringRef_w = StringRef_w();
extern AXL_SELECT_ANY const StringRef_utf8  g_nullStringRef_utf8 = StringRef_utf8();
extern AXL_SELECT_ANY const StringRef_utf16 g_nullStringRef_utf16 = StringRef_utf16();
extern AXL_SELECT_ANY const StringRef_utf32 g_nullStringRef_utf32 = StringRef_utf32();

extern AXL_SELECT_ANY const String       g_nullString = String();
extern AXL_SELECT_ANY const String_w     g_nullString_w = String_w();
extern AXL_SELECT_ANY const String_utf8  g_nullString_utf8 = String_utf8();
extern AXL_SELECT_ANY const String_utf16 g_nullString_utf16 = String_utf16();
extern AXL_SELECT_ANY const String_utf32 g_nullString_utf32 = String_utf32();

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

// specializations for ArgType

template <>
struct ArgTypeSelector<String_utf8> {
	typedef const StringRef_utf8& Type;
};

template <>
struct ArgTypeSelector<String_utf16> {
	typedef const StringRef_utf16& Type;
};

template <>
struct ArgTypeSelector<String_utf32> {
	typedef const StringRef_utf32& Type;
};

//..............................................................................

// to support literal + axl::sl::String

template <typename C>
StringBase<C>
operator + (
	const char* p,
	const StringRefBase<C>& src
) {
	StringBase<C> string(p);
	string += src;
	return string;
}

template <typename C>
StringBase<C>
operator + (
	const wchar_t* p,
	const StringRefBase<C>& src
) {
	StringBase<C> string(p);
	string += src;
	return string;
}

template <
	typename C,
	typename CP,
	typename = typename std::enable_if<std::is_integral<CP>::value>::type
>
StringBase<C>
operator + (
	CP c,
	const StringRefBase<C>& src
) {
	StringBase<C> string;
	string.copyCp(c);
	string += src;
	return string;
}

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

inline
String
formatString_va(
	const char* formatString,
	axl_va_list va
) {
	String string;
	string.format_va(formatString, va);
	return string;
}

inline
String
formatString(
	const char* formatString,
	...
) {
	AXL_VA_DECL(va, formatString);
	return formatString_va(formatString, va);
}

inline
String_w
formatString_w_va(
	const wchar_t* formatString,
	axl_va_list va
) {
	String_w string;
	string.format_va(formatString, va);
	return string;
}

inline
String_w
formatString_w(
	const wchar_t* formatString,
	...
) {
	AXL_VA_DECL(va, formatString);
	return formatString_w_va(formatString, va);
}

//..............................................................................

#define AXL_STR_DECL(name, s) static const sl::StringRef name((s), lengthof(s), true);
#define AXL_STR_W_DECL(name, s) static const sl::StringRef_w name((s), lengthof(s), true);

#define AXL_STR(s) ([]() -> const sl::StringRef& { \
	AXL_STR_DECL(string, s);\
	return string; \
}())

#define AXL_STR_W(s) ([]() -> const sl::StringRef_w& { \
	AXL_STR_W_DECL(string, s);\
	return string; \
}())

//..............................................................................

} // namespace sl
} // namespace axl
