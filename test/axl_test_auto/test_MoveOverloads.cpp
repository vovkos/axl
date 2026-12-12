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

// audits overload resolution between `f(ValueArg)` and the EnableIfRvRef-guarded
// `template <typename V, ...> f(V&&)` across all axl_sl containers

#include "pch.h"

namespace {

//..............................................................................

// which path delivered the probe into the container

enum Path {
	Path_None,  // nothing observed
	Path_Ref,   // ValueArg: constructed/assigned from `const AuditRef&`
	Path_Move,  // V&&: move-constructed/move-assigned from the probe
	Path_Copy,  // copy-constructed/copy-assigned from the probe
	Path_Temp,  // a temporary Value was materialized from `const char*`
	Path_Mixed, // more than one event -- unexpected
};

struct Audit {
	size_t m_refCount;
	size_t m_moveCount;
	size_t m_copyCount;
	size_t m_tempCount;

	void
	reset() {
		m_refCount = m_moveCount = m_copyCount = m_tempCount = 0;
	}

	Path
	getPath() const {
		size_t total = m_refCount + m_moveCount + m_copyCount + m_tempCount;
		return
			total == 0 ? Path_None :
			total > 1 ? Path_Mixed :
			m_refCount ? Path_Ref :
			m_moveCount ? Path_Move :
			m_copyCount ? Path_Copy :
			Path_Temp;
	}
};

Audit g_audit;

// only operations reading from a tagged source are counted -- containers shuffling
// their own elements (array shifts, b-tree leaf moves, rehashing) produce untagged
// copies and don't pollute the audit

enum Probe {
	Probe_Tag,
};

// `StringRef` analog

struct AuditRef {
	bool m_isTagged;

	AuditRef() {
		m_isTagged = false;
	}

	AuditRef(const char*) {
		m_isTagged = true; // only the test passes `const char*`
	}
};

// `String` analog: ValueArg is `const AuditRef&` (see ArgTypeSelector below)

struct AuditValue: AuditRef {
	AuditValue() {}

	AuditValue(Probe) {
		m_isTagged = true;
	}

	AuditValue(const char*) {
		g_audit.m_tempCount++;
	}

	AuditValue(const AuditRef& src) {
		if (src.m_isTagged)
			g_audit.m_refCount++;
	}

	AuditValue(const AuditValue& src) {
		if (src.m_isTagged)
			g_audit.m_copyCount++;
	}

	AuditValue(AuditValue&& src) {
		if (src.m_isTagged)
			g_audit.m_moveCount++;
	}

	AuditValue&
	operator = (const AuditRef& src) {
		if (src.m_isTagged)
			g_audit.m_refCount++;

		m_isTagged = false;
		return *this;
	}

	AuditValue&
	operator = (const AuditValue& src) {
		if (src.m_isTagged)
			g_audit.m_copyCount++;

		m_isTagged = false;
		return *this;
	}

	AuditValue&
	operator = (AuditValue&& src) {
		if (src.m_isTagged)
			g_audit.m_moveCount++;

		m_isTagged = false;
		return *this;
	}
};

// STL-shape analog: no ArgTypeSelector specialization, ValueArg is `const AuditPlain&`

struct AuditPlain {
	bool m_isTagged;

	AuditPlain() {
		m_isTagged = false;
	}

	AuditPlain(Probe) {
		m_isTagged = true;
	}

	AuditPlain(const char*) {
		g_audit.m_tempCount++;
		m_isTagged = true; // the temporary is the probe now
	}

	AuditPlain(const AuditPlain& src) {
		m_isTagged = false;
		if (src.m_isTagged)
			g_audit.m_copyCount++;
	}

	AuditPlain(AuditPlain&& src) {
		m_isTagged = false;
		if (src.m_isTagged)
			g_audit.m_moveCount++;
	}
};

} // namespace

namespace axl {
namespace sl {

template <>
struct ArgTypeSelector<AuditValue> {
	typedef const AuditRef& Type;
};

} // namespace sl
} // namespace axl

namespace {

//..............................................................................

#define AUDIT(expected, ...) \
	do { \
		g_audit.reset(); \
		__VA_ARGS__; \
		AXL_TEST_ASSERT(g_audit.getPath() == expected); \
	} while (0)

// compile-time: the guard itself

template <
	typename V,
	typename Value,
	typename = void
>
struct HasRvRef: std::false_type {};

template <
	typename V,
	typename Value
>
struct HasRvRef<V, Value, sl::EnableIfRvRef<V, Value> >: std::true_type {};

static_assert(HasRvRef<AuditValue, AuditValue>::value, "exact rvalue must be accepted");
static_assert(!HasRvRef<AuditValue&, AuditValue>::value, "lvalue must be refused");
static_assert(!HasRvRef<const AuditValue&, AuditValue>::value, "const lvalue must be refused");
static_assert(!HasRvRef<const AuditValue, AuditValue>::value, "const rvalue must be refused");
static_assert(!HasRvRef<const char*, AuditValue>::value, "convertible must be refused");
static_assert(!HasRvRef<AuditRef, AuditValue>::value, "base must be refused");
static_assert(!HasRvRef<int, int>::value, "scalars must be refused");
static_assert(!HasRvRef<void*, void*>::value, "scalars must be refused");
static_assert(HasRvRef<sl::String, sl::String>::value, "String rvalue must be accepted");
static_assert(!HasRvRef<sl::StringRef, sl::String>::value, "StringRef must be refused");

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

void
testBoxList() {
	typedef sl::BoxList<AuditValue> List;

	List list;
	AuditValue a(Probe_Tag);
	const AuditValue c(Probe_Tag);

	AUDIT(Path_Ref, list.insertTail("src"));
	AUDIT(Path_Ref, list.insertTail(a));
	AUDIT(Path_Ref, list.insertTail(c));
	AUDIT(Path_Ref, list.insertTail(std::move(c))); // const rvalue -> ValueArg
	AUDIT(Path_Move, list.insertTail(AuditValue(Probe_Tag)));
	AUDIT(Path_Move, list.insertTail(std::move(a)));

	AUDIT(Path_Ref, list.insertHead("src"));
	AUDIT(Path_Move, list.insertHead(AuditValue(Probe_Tag)));
	AUDIT(Path_Ref, list.insertBefore("src", list.getHead()));
	AUDIT(Path_Move, list.insertBefore(AuditValue(Probe_Tag), list.getHead()));
	AUDIT(Path_Ref, list.insertAfter("src", list.getHead()));
	AUDIT(Path_Move, list.insertAfter(AuditValue(Probe_Tag), list.getHead()));
}

void
testArray() {
	sl::Array<AuditValue> array;
	array.reserve(16); // no growth moves (they'd be untagged anyway)

	AuditValue a(Probe_Tag);

	AUDIT(Path_Ref, array.append("src"));
	AUDIT(Path_Ref, array.append(a));
	AUDIT(Path_Move, array.append(AuditValue(Probe_Tag)));
	AUDIT(Path_Move, array.append(std::move(a)));
	AUDIT(Path_Ref, array.insert(0, "src"));
	AUDIT(Path_Move, array.insert(0, AuditValue(Probe_Tag)));
}

template <typename Map>
void
testMap() {
	Map map;
	AuditValue a(Probe_Tag);
	bool isNew;

	AUDIT(Path_Ref, map.add(1, "src"));
	AUDIT(Path_Ref, map.add(2, a));
	AUDIT(Path_Move, map.add(3, AuditValue(Probe_Tag)));
	AUDIT(Path_Move, map.add(4, std::move(a)));
	AUDIT(Path_Ref, map.add(5, "src", &isNew));
	AUDIT(Path_Move, map.add(6, AuditValue(Probe_Tag), &isNew));
	AUDIT(Path_Ref, map.addIfNotExists(7, "src"));
	AUDIT(Path_Move, map.addIfNotExists(8, AuditValue(Probe_Tag)));
}

template <typename Map>
void
testMapNoIsNew() {
	Map map;
	AuditValue a(Probe_Tag);

	AUDIT(Path_Ref, map.add(1, "src"));
	AUDIT(Path_Ref, map.add(2, a));
	AUDIT(Path_Move, map.add(3, AuditValue(Probe_Tag)));
	AUDIT(Path_Move, map.add(4, std::move(a)));
	AUDIT(Path_Ref, map.addIfNotExists(5, "src"));
	AUDIT(Path_Move, map.addIfNotExists(6, AuditValue(Probe_Tag)));
}

template <typename Tree>
void
testStatTree() {
	Tree tree;

	AUDIT(Path_Ref, tree.insertTail(1, "src"));
	AUDIT(Path_Move, tree.insertTail(1, AuditValue(Probe_Tag)));
	AUDIT(Path_Ref, tree.insertHead(1, "src"));
	AUDIT(Path_Move, tree.insertHead(1, AuditValue(Probe_Tag)));
	AUDIT(Path_Ref, tree.insertBefore(1, "src", tree.getHead()));
	AUDIT(Path_Move, tree.insertBefore(1, AuditValue(Probe_Tag), tree.getHead()));
	AUDIT(Path_Ref, tree.insertAfter(1, "src", tree.getHead()));
	AUDIT(Path_Move, tree.insertAfter(1, AuditValue(Probe_Tag), tree.getHead()));
}

void
testSlruCache() {
	sl::SlruCache<int, AuditValue, sl::SimpleHashTable> cache;
	AuditValue a(Probe_Tag);

	AUDIT(Path_Ref, cache.add(1, "src"));
	AUDIT(Path_Ref, cache.add(2, a));
	AUDIT(Path_Move, cache.add(3, AuditValue(Probe_Tag)));
}

void
testHandleTable() {
	sl::HandleTable<AuditValue> table;
	AuditValue a(Probe_Tag);

	AUDIT(Path_Ref, table.add("src"));
	AUDIT(Path_Ref, table.add(a));
	AUDIT(Path_Move, table.add(AuditValue(Probe_Tag)));
	AUDIT(Path_Ref, table.add(100, "src"));
	AUDIT(Path_Move, table.add(200, AuditValue(Probe_Tag)));
}

void
testPlain() {
	// STL shape: a convertible rvalue is refused by the guard, so the temporary
	// binds to `const AuditPlain&` and gets copied (not moved) into the entry

	sl::BoxList<AuditPlain> list;
	AuditPlain a(Probe_Tag);

	AUDIT(Path_Copy, list.insertTail(a));
	AUDIT(Path_Move, list.insertTail(AuditPlain(Probe_Tag)));
	AUDIT(Path_Move, list.insertTail(std::move(a)));

	g_audit.reset();
	list.insertTail("src");
	AXL_TEST_ASSERT(g_audit.m_tempCount == 1 && g_audit.m_copyCount == 1 && g_audit.m_moveCount == 0);
}

void
testScalars() {
	// compiles == no `f(Value)` vs `f(Value&&)` ambiguity

	sl::BoxList<int> list;
	int i = 1;
	list.insertTail(i);
	list.insertTail(2);
	list.insertTail(std::move(i));

	sl::Array<int> array;
	short s = 3;
	array.append(s);
	array.append(4);

	sl::SimpleHashTable<int, int> map;
	map.add(1, 1);
	map.add(2, i);

	AXL_TEST_ASSERT(list.getCount() == 3 && array.getCount() == 2 && map.getCount() == 2);
}

void
testString() {
	// the original gcc/clang ambiguity, plus observable outcomes

	sl::BoxList<sl::String> list;
	const char* p = "abc";
	list.insertTail(p);
	list.insertTail("literal");
	list.insertTail(sl::StringRef("ref"));

	sl::String a = "shared";
	list.insertTail(a);
	AXL_TEST_ASSERT(*list.getTail() == "shared" && list.getTail()->cp() == a.cp()); // shared, no alloc

	const char* buffer = a.cp();
	list.insertTail(std::move(a));
	AXL_TEST_ASSERT(list.getTail()->cp() == buffer && a.isEmpty()); // stolen
}

void
run() {
	testBoxList();
	testArray();
	testMap<sl::SimpleHashTable<int, AuditValue> >();
	testMap<sl::RbTree<int, AuditValue> >();
	testMapNoIsNew<sl::RobinHashTable<int, AuditValue, sl::HashInt<int> > >();
	testMapNoIsNew<sl::QuadraticHashTable<int, -1, -2, AuditValue, sl::HashInt<int> > >();
	testStatTree<sl::StatBTree<size_t, AuditValue, 4> >();
	testStatTree<sl::StatRbTree<size_t, AuditValue> >();
	testSlruCache();
	testHandleTable();
	testPlain();
	testScalars();
	testString();
}

//..............................................................................

AXL_TEST_ADD("test_MoveOverloads", run)

}
