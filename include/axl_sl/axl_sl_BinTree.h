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

#define _AXL_SL_BINTREE_H

#include "axl_sl_BinTreeBase.h"
#include "axl_sl_MapEntry.h"

namespace axl {
namespace sl {

//..............................................................................

template <
	typename Key,
	typename Value,
	typename Balancer,
	typename KeyValueArgs = ArgTypes<Key, Value>
>
struct BinTreeNode : public BinTreeNodeBase<
	BinTreeNode<Key, Value, Balancer, KeyValueArgs>,
	MapEntry<Key, Value, KeyValueArgs>,
	typename std::tuple_element<0, KeyValueArgs>::type,
	Balancer
> {
	typedef sl::MapEntry<Key, Value, KeyValueArgs> MapEntry;
	typedef typename MapEntry::KeyArg KeyArg;
	typedef typename MapEntry::ValueArg ValueArg;
	typedef typename MapEntry::RvRefValueArg RvRefValueArg;
	typedef sl::BinTreeNodeBase<BinTreeNode, MapEntry, KeyArg, Balancer> BinTreeNodeBase;

	template <
		typename Node,
		typename Balancer2,
		typename Cmp
	>
	friend class BinTree;

	BinTreeNode(
		KeyArg key,
		BinTreeNode* parent
	):
		BinTreeNodeBase(key, parent) {}

	BinTreeNode(
		KeyArg key,
		ValueArg value,
		BinTreeNode* parent
	):
		BinTreeNodeBase(key, value, parent) {}

	BinTreeNode(
		KeyArg key,
		RvRefValueArg value,
		BinTreeNode* parent
	):
		BinTreeNodeBase(key, std::move(value), parent) {}
};

// . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . . .

template <
	typename Node0,
	typename Balancer,
	typename Cmp
>
class BinTree: public BinTreeBase<
	BinTree<Node0, Balancer, Cmp>,
	Node0,
	Balancer
> {
public:
	typedef Node0 Node;
	typedef typename Node::Key Key;
	typedef typename Node::Value Value;
	typedef typename Node::KeyArg KeyArg;
	typedef typename Node::ValueArg ValueArg;
	typedef typename Node::RvRefValueArg RvRefValueArg;
	typedef sl::Iterator<Node> Iterator;
	typedef sl::ConstIterator<Node> ConstIterator;

protected:
	struct PreVisitResult {
		Node* m_parent; // NULL if the tree is empty
		Iterator m_iterator;
		bool m_isLeft;

		PreVisitResult(
			Node* parent,
			bool isLeft = false,
			const Iterator& iterator = Iterator()
		) {
			m_parent = parent;
			m_iterator = iterator;
			m_isLeft = isLeft;
		}
	};

protected:
	Cmp m_cmp;

public:
	explicit BinTree(const Cmp& cmp = Cmp()) {
		m_cmp = cmp;
	}

	Value&
	operator [] (KeyArg key) {
		return visit(key)->m_value;
	}

	const Value&
	operator [] (KeyArg key) const {
		return const_cast<BinTree*>(this)->visit(key)->m_value;
	}

	Iterator
	find(KeyArg key) {
		Node* leNode = findLeNode(key);
		return leNode && !m_cmp(leNode->m_key, key) ? leNode : NULL;
	}

	ConstIterator
	find(KeyArg key) const {
		return const_cast<BinTree*>(this)->find(key);
	}

	template <RelOpKind opKind>
	Iterator
	find(KeyArg key) {
		Node* leNode = findLeNode(key);
		switch (opKind) {
		case RelOpKind_Lt:
			return leNode ?
				m_cmp(leNode->m_key, key) ? leNode : Iterator(leNode).getPrev() :
				NULL;

		case RelOpKind_Le:
			return leNode;

		case RelOpKind_Gt:
			return leNode ? Iterator(leNode).getNext() : this->getHead();

		case RelOpKind_Ge:
			return leNode ?
				!m_cmp(leNode->m_key, key) ? leNode : Iterator(leNode).getNext() :
				this->getHead();

		default:
			return leNode && !m_cmp(leNode->m_key, key) ? leNode : NULL;
		}
	}

	template <RelOpKind opKind>
	ConstIterator
	find(KeyArg key) const {
		return const_cast<BinTree*>(this)->find<opKind>(key);
	}

	Value
	findValue(
		KeyArg key,
		ValueArg undefinedValue
	) const {
		ConstIterator it = find(key);
		return it ? it->m_value : undefinedValue;
	}

	template <RelOpKind opKind>
	Value
	findValue(
		KeyArg key,
		ValueArg undefinedValue
	) const {
		ConstIterator it = find<opKind>(key);
		return it ? it->m_value : undefinedValue;
	}

	Iterator
	visit(KeyArg key) {
		return visitImpl(key);
	}

	Iterator
	add(
		KeyArg key,
		ValueArg value
	) {
		return visitImpl<ValueArg>(key, value);
	}

	template <
		typename V,
		typename = EnableIfRvRef<V, Value>
	>
	Iterator
	add(
		KeyArg key,
		V&& value
	) {
		return visitImpl<RvRefValueArg>(key, std::move(value));
	}

	Iterator
	add(
		KeyArg key,
		ValueArg value,
		bool* isNew
	) {
		return addExImpl<ValueArg>(key, value, isNew);
	}

	template <
		typename V,
		typename = EnableIfRvRef<V, Value>
	>
	Iterator
	add(
		KeyArg key,
		V&& value,
		bool* isNew
	) {
		return addExImpl<RvRefValueArg>(key, std::move(value), isNew);
	}

	Iterator
	addIfNotExists(
		KeyArg key,
		ValueArg value
	) {
		return visitImpl<ValueArg, false>(key, value);
	}

	template <
		typename V,
		typename = EnableIfRvRef<V, Value>
	>
	Iterator
	addIfNotExists(
		KeyArg key,
		V&& value
	) {
		return visitImpl<RvRefValueArg, false>(key, std::move(value));
	}

	bool
	eraseKey(KeyArg key) {
		Iterator it = find(key);
		if (!it)
			return false;

		this->erase(it);
		return true;
	}

#ifdef _AXL_DEBUG
	void
	assertValid() const {
		ASSERT(!this->m_root || !this->m_root->m_parent);

		ConstIterator it = this->getHead();
		size_t count = 0;
		assertValidNode(this->m_root, NULL, NULL, &it, &count);

		ASSERT(!it); // the chain must hold no nodes the tree doesn't
		ASSERT(count == this->getCount());
	}
#endif

protected:
	PreVisitResult
	preVisit(KeyArg key) {
		Node* node = this->m_root;
		if (!node)
			return PreVisitResult(NULL);

		for (;;)
			if (m_cmp(key, node->m_key)) {
				if (!node->m_left)
					return PreVisitResult(node, true);

				node = node->m_left;
			} else if (m_cmp(node->m_key, key)) {
				if (!node->m_right)
					return PreVisitResult(node, false);

				node = node->m_right;
			} else
				return PreVisitResult(NULL, false, node);
	}

	Iterator
	addEntry(
		const PreVisitResult& result,
		Node* node
	) {
		Node* parent = result.m_parent;
		if (!parent) {
			this->m_root = node;
			return this->m_nodeList.insertTail(node);
		}

		if (result.m_isLeft) {
			parent->m_left = node;
			this->m_nodeList.insertBefore(node, parent);
		} else {
			parent->m_right = node;
			this->m_nodeList.insertAfter(node, parent);
		}

		Balancer::onInsert(this, node);
		return node;
	}

	Iterator
	visitImpl(KeyArg key) {
		PreVisitResult result = preVisit(key);
		return result.m_iterator ?
			result.m_iterator :
			addEntry(result, new Node(key, result.m_parent));
	}

	template <
		typename V,
		bool canOverwrite = true
	>
	Iterator
	visitImpl(
		KeyArg key,
		NonDeducedType<V> value
	) {
		PreVisitResult result = preVisit(key);
		if (!result.m_iterator) {
			Node* node = new Node(key, std::forward<V>(value), result.m_parent);
			return addEntry(result, node);
		} else if (!canOverwrite)
			return NULL;
		else {
			result.m_iterator->m_value = std::forward<V>(value);
			return result.m_iterator;
		}
	}

	template <typename V>
	Iterator
	addExImpl(
		KeyArg key,
		NonDeducedType<V> value,
		bool* isNew
	) {
		ASSERT(isNew);

		size_t prevCount = this->getCount();
		Iterator it = visitImpl<V>(key, std::forward<V>(value));
		*isNew = this->getCount() > prevCount;
		return it;
	}

	Node*
	findLeNode(KeyArg key) {
		Node* leNode = NULL;
		Node* node = this->m_root;
		while (node)
			if (m_cmp(key, node->m_key))
				node = node->m_left;
			else {
				leNode = node;
				node = node->m_right;
			}

		return leNode;
	}

	void
	adjustKey(
		Node* x,
		KeyArg key // the tree order must stays intact!
	) {
		ASSERT(!x->m_prev || m_cmp(((Node*)x->m_prev)->m_key, key));
		ASSERT(!x->m_next || m_cmp(key, ((Node*)x->m_next)->m_key));
		x->m_key = key;
	}

#ifdef _AXL_DEBUG
	void
	assertValidNode(
		const Node* p,
		const Node* lowerBound,
		const Node* higherBound,
		ConstIterator* it,
		size_t* count
	) const {
		if (!p)
			return;

		if (lowerBound)
			ASSERT(m_cmp(lowerBound->m_key, p->m_key)); // strictly greater than the lower bound

		if (higherBound)
			ASSERT(m_cmp(p->m_key, higherBound->m_key)); // strictly less than the upper bound

		if (p->m_left)
			ASSERT(p->m_left->m_parent == p);

		if (p->m_right)
			ASSERT(p->m_right->m_parent == p);

		assertValidNode(p->m_left, lowerBound, p, it, count);

		ASSERT(*it && *(*it) == p); // in-order position must match the chain
		(*it)++;
		(*count)++;

		assertValidNode(p->m_right, p, higherBound, it, count);
	}
#endif
};

//..............................................................................

} // namespace sl
} // namespace axl
