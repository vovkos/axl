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
