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

#define _AXL_SL_STATBINTREE_H

#include "axl_sl_BinTreeBase.h"
#include "axl_sl_Operator.h"

namespace axl {
namespace sl {

//..............................................................................

template <
	typename Stat0,
	typename Value0,
	typename StatValueArgs0 = ArgTypes<Stat0, Value0>
>
struct StatEntry: ListLink {
	typedef Stat0 Stat;
	typedef Value0 Value;
	typedef typename std::tuple_element<0, StatValueArgs0>::type StatArg;
	typedef typename std::tuple_element<1, StatValueArgs0>::type ValueArg;
	typedef RvRefArgType<Value, ValueArg> RvRefValueArg;

protected:
	Stat m_selfStat;
	Stat m_fullStat;

public:
	Value m_value;

public:
	StatEntry(StatArg stat):
		m_selfStat(stat),
		m_fullStat(stat),
		m_value() {}

	StatEntry(
		StatArg stat,
		ValueArg value
	):
		m_selfStat(stat),
		m_fullStat(stat),
		m_value(value) {}

	StatEntry(
		StatArg stat,
		RvRefValueArg value
	):
		m_selfStat(stat),
		m_fullStat(stat),
		m_value(std::move(value)) {}

	StatArg
	getSelfStat() const {
		return m_selfStat;
	}

	StatArg
	getFullStat() const {
		return m_fullStat;
	}

	Stat
	getChildStat() const {
		Stat stat = m_fullStat;
		stat -= m_selfStat; // this way Stat doesn't need a binary minus op
		return stat;
	}
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

template <
	typename Stat,
	typename Value,
	typename Balancer,
	typename StatValueArgs = ArgTypes<Stat, Value>
>
struct StatBinTreeNode: public BinTreeNodeBase<
	StatBinTreeNode<Stat, Value, Balancer, StatValueArgs>,
	StatEntry<Stat, Value, StatValueArgs>,
	typename std::tuple_element<0, StatValueArgs>::type,
	Balancer
> {
	typedef sl::StatEntry<Stat, Value, StatValueArgs> StatEntry;
	typedef typename StatEntry::StatArg StatArg;
	typedef typename StatEntry::ValueArg ValueArg;
	typedef typename StatEntry::RvRefValueArg RvRefValueArg;
	typedef sl::BinTreeNodeBase<StatBinTreeNode, StatEntry, StatArg, Balancer> BinTreeNodeBase;

	template <
		typename Node,
		typename Balancer2
	>
	friend class StatBinTree;

	StatBinTreeNode(
		StatArg stat,
		StatBinTreeNode* parent
	):
		BinTreeNodeBase(stat, parent) {}

	StatBinTreeNode(
		StatArg stat,
		ValueArg value,
		StatBinTreeNode* parent
	):
		BinTreeNodeBase(stat, value, parent) {}

	StatBinTreeNode(
		StatArg stat,
		RvRefValueArg value,
		StatBinTreeNode* parent
	):
		BinTreeNodeBase(stat, std::move(value), parent) {}

	void
	addStat(StatArg delta) {
		modifyStat<AddAssign<Stat, StatArg>, StatArg>(delta);
	}

	template <typename SubStat>
	void
	addSubStat(const SubStat& delta) {
		modifyStat<AddAssign<Stat, const SubStat&>, const SubStat&>(delta);
	}

	void
	subStat(StatArg delta) {
		modifyStat<SubAssign<Stat, StatArg>, StatArg>(delta);
	}

	template <typename SubStat>
	void
	subSubStat(const SubStat& delta) {
		modifyStat<SubAssign<Stat, const SubStat&>, const SubStat&>(delta);
	}

protected:
	template <
		typename Op,
		typename StatArg2
	>
	void
	modifyStat(StatArg2 delta) {
		Op()(this->m_selfStat, delta);
		Op()(this->m_fullStat, delta);

		for (StatBinTreeNode* p = this->m_parent; p; p = p->m_parent)
			Op()(p->m_fullStat, delta);
	}
};

//..............................................................................

template <
	typename Node0,
	typename Balancer0
>
class StatBinTree: public BinTreeBase<
	StatBinTree<Node0, Balancer0>,
	Node0,
	Balancer0
> {
	template <
		typename T2,
		typename Node2,
		typename Balancer2
	>
	friend class BinTreeBase;

	friend Balancer0;

public:
	typedef Node0 Node;
	typedef Balancer0 Balancer;
	typedef typename Node::Stat Stat;
	typedef typename Node::Value Value;
	typedef typename Node::StatArg StatArg;
	typedef typename Node::ValueArg ValueArg;
	typedef typename Node::RvRefValueArg RvRefValueArg;
	typedef sl::BinTreeBase<StatBinTree, Node, Balancer> BinTreeBase;
	typedef sl::Iterator<Node> Iterator;
	typedef sl::ConstIterator<Node> ConstIterator;

public:
	// the grand total over every element

	Stat
	getFullStat() const {
		return getFullSubStat<Stat>();
	}

	template <typename SubStat>
	SubStat
	getFullSubStat() const {
		return this->m_root ? SubStat(this->m_root->m_fullStat) : SubStat();
	}

	// the total over everything up to (and including) Iterator it

	Stat
	calcPrefixStat(ConstIterator it) const {
		return calcPrefixSubStat<Stat>(it);
	}

	template <typename SubStat>
	SubStat
	calcPrefixSubStat(ConstIterator it) const {
		if (!it)
			return SubStat();

		const Node* p = *it;
		SubStat stat = p->m_fullStat;
		if (p->m_right)
			stat -= p->m_right->m_fullStat;

		for (; p->m_parent; p = p->m_parent)
			if (p == p->m_parent->m_right) {
				stat += p->m_parent->m_fullStat;
				stat -= p->m_fullStat;
			}

		return stat;
	}

	// findPrefixStatGe(arg) returns first element with prefix >= arg

	Iterator
	findPrefixStatGe(
		StatArg targetStat,
		Stat* offset = NULL
	) {
		return findPrefixStatGeImpl<Stat, StatArg>(targetStat, offset);
	}

	ConstIterator
	findPrefixStatGe(
		StatArg targetStat,
		Stat* offset = NULL
	) const {
		return const_cast<StatBinTree*>(this)->findPrefixStatGeImpl<Stat, StatArg>(targetStat, offset);
	}

	// this overload descends on a single field of a multi-field stat

	template <typename SubStat>
	Iterator
	findPrefixSubStatGe(
		const SubStat& targetStat,
		SubStat* offset = NULL
	) {
		return findPrefixStatGeImpl<SubStat, const SubStat&>(targetStat, offset);
	}

	template <typename SubStat>
	ConstIterator
	findPrefixSubStatGe(
		const SubStat& targetStat,
		SubStat* offset = NULL
	) const {
		return const_cast<StatBinTree*>(this)->findPrefixStatGeImpl<SubStat, const SubStat&>(targetStat, offset);
	}

	Iterator
	findPrefixStatEq(StatArg targetStat) {
		return findPrefixStatEqImpl<Stat, StatArg>(targetStat);
	}

	ConstIterator
	findPrefixStatEq(StatArg targetStat) const {
		return const_cast<StatBinTree*>(this)->findPrefixStatEqImpl<Stat, StatArg>(targetStat);
	}

	template <typename SubStat>
	Iterator
	findPrefixSubStatEq(const SubStat& targetStat) {
		return findPrefixStatEqImpl<SubStat, const SubStat&>(targetStat);
	}

	template <typename SubStat>
	ConstIterator
	findPrefixSubStatEq(const SubStat& targetStat) const {
		return const_cast<StatBinTree*>(this)->findPrefixStatEqImpl<SubStat, const SubStat&>(targetStat);
	}

	// insertion

	Iterator
	insertHead(StatArg stat) {
		return !this->m_root ?
			insertRoot(stat) :
			insertLeft(stat, this->findLeftmostChild(this->m_root));
	}

	Iterator
	insertHead(
		StatArg stat,
		ValueArg value
	) {
		return insertHeadImpl<ValueArg>(stat, value);
	}

	template <
		typename V,
		typename = EnableIfRvRef<V, Value>
	>
	Iterator
	insertHead(
		StatArg stat,
		V&& value
	) {
		return insertHeadImpl<RvRefValueArg>(stat, std::move(value));
	}

	Iterator
	insertTail(StatArg stat) {
		return !this->m_root ?
			insertRoot(stat) :
			insertRight(stat, this->findRightmostChild(this->m_root));
	}

	Iterator
	insertTail(
		StatArg stat,
		ValueArg value
	) {
		return insertTailImpl<ValueArg>(stat, value);
	}

	template <
		typename V,
		typename = EnableIfRvRef<V, Value>
	>
	Iterator
	insertTail(
		StatArg stat,
		V&& value
	) {
		return insertTailImpl<RvRefValueArg>(stat, std::move(value));
	}

	Iterator
	insertBefore(
		StatArg stat,
		ConstIterator beforeIt
	) {
		if (!beforeIt)
			return insertTail(stat);

		Node* p = (Node*)*beforeIt;
		return !p->m_left ?
			insertLeft(stat, p) :
			insertRight(stat, this->findRightmostChild(p->m_left));
	}

	Iterator
	insertBefore(
		StatArg stat,
		ValueArg value,
		ConstIterator beforeIt
	) {
		return insertBeforeImpl<ValueArg>(stat, value, beforeIt);
	}

	template <
		typename V,
		typename = EnableIfRvRef<V, Value>
	>
	Iterator
	insertBefore(
		StatArg stat,
		V&& value,
		ConstIterator beforeIt
	) {
		return insertBeforeImpl<RvRefValueArg>(stat, std::move(value), beforeIt);
	}

	Iterator
	insertAfter(
		StatArg stat,
		ConstIterator afterIt
	) {
		if (!afterIt)
			return insertHead(stat);

		Node* p = (Node*)*afterIt;
		return !p->m_right ?
			insertRight(stat, p) :
			insertLeft(stat, this->findLeftmostChild(p->m_right));
	}

	Iterator
	insertAfter(
		StatArg stat,
		ValueArg value,
		ConstIterator afterIt
	) {
		return insertAfterImpl<ValueArg>(stat, value, afterIt);
	}

	template <
		typename V,
		typename = EnableIfRvRef<V, Value>
	>
	Iterator
	insertAfter(
		StatArg stat,
		V&& value,
		ConstIterator afterIt
	) {
		return insertAfterImpl<RvRefValueArg>(stat, std::move(value), afterIt);
	}

#ifdef _AXL_DEBUG
	void
	assertValid() const {
		ASSERT(!this->m_root || !this->m_root->m_parent);

		ConstIterator it = this->getHead();
		size_t count = 0;
		assertValidNode(this->m_root, &it, &count);

		ASSERT(!it); // the chain must be exhausted, i.e. hold no extra nodes
		ASSERT(count == this->getCount());
	}
#endif

protected:
	template <
		typename Stat2,
		typename StatArg2
	>
	Iterator
	findPrefixStatGeImpl(
		StatArg2 targetStat,
		Stat2* offset
	) {
		Stat2 stat = targetStat;
		for (Node* p = this->m_root; p;) {
			if (p->m_left) {
				Stat2 leftStat = p->m_left->m_fullStat;
				if (!(leftStat < stat)) { // go left
					p = p->m_left;
					continue;
				}

				stat -= leftStat;
			}

			Stat2 midStat = p->m_selfStat;
			if (!(midStat < stat)) { // found it
				if (offset)
					*offset = stat;

				return p;
			}

			stat -= midStat;
			p = p->m_right; // go right
		}

		return Iterator(); // past the grand total
	}

	template <
		typename Stat2,
		typename StatArg2
	>
	Iterator
	findPrefixStatEqImpl(StatArg2 targetStat) {
		Stat2 offset;
		Iterator it = findPrefixStatGeImpl<Stat2, StatArg2>(targetStat, &offset);
		return it && offset == Stat2(it->m_selfStat) ? it : Iterator();
	}

	template <typename V>
	Iterator
	insertHeadImpl(
		StatArg stat,
		NonDeducedType<V> value
	) {
		return !this->m_root ?
			insertRoot<V>(stat, std::forward<V>(value)) :
			insertLeft<V>(stat, std::forward<V>(value), this->findLeftmostChild(this->m_root));
	}

	template <typename V>
	Iterator
	insertTailImpl(
		StatArg stat,
		NonDeducedType<V> value
	) {
		return !this->m_root ?
			insertRoot<V>(stat, std::forward<V>(value)) :
			insertRight<V>(stat, std::forward<V>(value), this->findRightmostChild(this->m_root));
	}

	template <typename V>
	Iterator
	insertBeforeImpl(
		StatArg stat,
		NonDeducedType<V> value,
		ConstIterator beforeIt
	) {
		if (!beforeIt)
			return insertTailImpl<V>(stat, std::forward<V>(value));

		Node* p = (Node*)*beforeIt;
		return !p->m_left ?
			insertLeft<V>(stat, std::forward<V>(value), p) :
			insertRight<V>(stat, std::forward<V>(value), this->findRightmostChild(p->m_left));
	}

	template <typename V>
	Iterator
	insertAfterImpl(
		StatArg stat,
		NonDeducedType<V> value,
		ConstIterator afterIt
	) {
		if (!afterIt)
			return insertHeadImpl<V>(stat, std::forward<V>(value));

		Node* p = (Node*)*afterIt;
		return !p->m_right ?
			insertRight<V>(stat, std::forward<V>(value), p) :
			insertLeft<V>(stat, std::forward<V>(value), this->findLeftmostChild(p->m_right));
	}

	Iterator
	insertRoot(StatArg stat) {
		ASSERT(!this->m_root);

		Node* node = new Node(stat, NULL);
		this->m_root = node;
		return this->m_nodeList.insertTail(node); // the root skips onInsert
	}

	template <typename V>
	Iterator
	insertRoot(
		StatArg stat,
		NonDeducedType<V> value
	) {
		ASSERT(!this->m_root);

		Node* node = new Node(stat, std::forward<V>(value), NULL);
		this->m_root = node;
		return this->m_nodeList.insertTail(node); // the root skips onInsert
	}

	Iterator
	insertLeft(
		StatArg stat,
		Node* parent
	) {
		ASSERT(!parent->m_left);

		Node* node = new Node(stat, parent);
		parent->m_left = node;
		addStat(node);
		Balancer::onInsert(this, node);
		return this->m_nodeList.insertBefore(node, parent);
	}

	template <typename V>
	Iterator
	insertLeft(
		StatArg stat,
		NonDeducedType<V> value,
		Node* parent
	) {
		ASSERT(!parent->m_left);

		Node* node = new Node(stat, std::forward<V>(value), parent);
		parent->m_left = node;
		addStat(node);
		Balancer::onInsert(this, node);
		return this->m_nodeList.insertBefore(node, parent);
	}

	Iterator
	insertRight(
		StatArg stat,
		Node* parent
	) {
		ASSERT(!parent->m_right);

		Node* node = new Node(stat, parent);
		parent->m_right = node;
		addStat(node);
		Balancer::onInsert(this, node);
		return this->m_nodeList.insertAfter(node, parent);
	}

	template <typename V>
	Iterator
	insertRight(
		StatArg stat,
		NonDeducedType<V> value,
		Node* parent
	) {
		ASSERT(!parent->m_right);

		Node* node = new Node(stat, std::forward<V>(value), parent);
		parent->m_right = node;
		addStat(node);
		Balancer::onInsert(this, node);
		return this->m_nodeList.insertAfter(node, parent);
	}

	void
	recalcStat(Node* p) {
		p->m_fullStat = p->m_selfStat;

		if (p->m_left)
			p->m_fullStat += p->m_left->m_fullStat;

		if (p->m_right)
			p->m_fullStat += p->m_right->m_fullStat;
	}

	void
	rotateLeft(Node* p) {
		Node* right = p->m_right;
		ASSERT(right);

		BinTreeBase::rotateLeft(p);
		right->m_fullStat = p->m_fullStat; // promoted node gets the old total
		recalcStat(p);                     // demoted node recomputes from children
	}

	void
	rotateRight(Node* p) {
		Node* left = p->m_left;
		ASSERT(left);

		BinTreeBase::rotateRight(p);
		left->m_fullStat = p->m_fullStat;  // promoted node gets the old total
		recalcStat(p);                     // demoted node recomputes from children
	}

	void
	addStat(Node* p0) {
		Stat stat = p0->m_selfStat;
		for (Node* p = p0->m_parent; p; p = p->m_parent)
			p->m_fullStat += stat;
	}

	void
	subStat(
		const Node* p0,
		const Node* end
	) {
		Stat stat = p0->m_selfStat;
		for (Node* p = p0->m_parent; p != end; p = p->m_parent)
			p->m_fullStat -= stat;
	}

	void
	updateStat(
		Node* dst,
		const Node* src
	) {
		dst->m_fullStat = src->m_fullStat;
		dst->m_fullStat -= src->m_selfStat; // this way Stat doesn't need a binary minus op
	}

#ifdef _AXL_DEBUG
	void
	assertValidNode(
		const Node* p,
		ConstIterator* it,
		size_t* count
	) const {
		if (!p)
			return;

		Stat stat = p->m_selfStat;

		if (p->m_left) {
			ASSERT(p->m_left->m_parent == p);
			stat += p->m_left->m_fullStat;
		}

		if (p->m_right) {
			ASSERT(p->m_right->m_parent == p);
			stat += p->m_right->m_fullStat;
		}

		ASSERT(p->m_fullStat == stat);

		assertValidNode(p->m_left, it, count);

		ASSERT(*it && *(*it) == p); // in-order position must match the chain
		(*it)++;
		(*count)++;

		assertValidNode(p->m_right, it, count);
	}
#endif
};

//..............................................................................

} // namespace sl
} // namespace axl
