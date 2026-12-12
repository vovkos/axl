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

#define _AXL_SL_ARGTYPE_H

#include "axl_g_Pch.h"

namespace axl {
namespace sl {

struct DisabledType; // never defined (used to disable template instantiations)

//..............................................................................

template <typename T>
struct ArgTypeSelector {
	typedef typename std::conditional<std::is_scalar<T>::value, T, const T&>::type Type;
};

template <typename T>
using ArgType = typename ArgTypeSelector<T>::Type;

template <typename... Ts>
using ArgTypes = std::tuple<ArgType<Ts>...>;

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

// parameter type for move overloads; only enabled for non-scalars (otherwise,
// move overloads would be ambiguous)

template <
	typename T,
	typename Arg = ArgType<T>
>
using RvRefArgType = typename std::conditional<
	!std::is_same<T, Arg>::value,
	T&&,
	DisabledType&&
>::type;

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

// SFINAE guard for move overloads written as `template <typename V, ...> f(V&& value)`
// next to a non-template `f(ValueArg value)`. A plain non-template `f(Value&&)` would be
// ambiguous in two cases:
//
//   1. scalars: ValueArg is `Value` (by value), so `f(Value)` vs `f(Value&&)` for an rvalue --
//      both are identity conversions, and the "rvalue binds better to &&" tie-break
//      doesn't apply because `f(Value)` is not a reference binding;
//
//   2. ValueArg is not `const Value&` (e.g. String -> `const StringRef&`): `const char*`
//      reaches both `StringRef` and `String` via different converting constructors --
//      the two user-defined conversions can't be ranked.
//
// A deduced `V&&` doesn't convert, so the guard accepts only a non-const rvalue of
// exactly Value (lvalues deduce V = Value&, const rvalues V = const Value), which fixes (2).
// Scalars are refused outright: there's nothing to move, so the move overload
// shouldn't exist (in the template form `f(Value)` would win anyway, as non-template)

template <
	typename T,
	typename Value
>
using EnableIfRvRef = typename std::enable_if<
	!std::is_scalar<Value>::value &&
	std::is_same<T, Value>::value
>::type;

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

// puts T into a non-deduced context, i.e. forces explicit template arguments
// (same as C++20 std::type_identity_t)

template <typename T>
struct NonDeducedTypeSelector {
	typedef T Type;
};

template <typename T>
using NonDeducedType = typename NonDeducedTypeSelector<T>::Type;

//..............................................................................

} // namespace sl
} // namespace axl
