// std::map as far as the game needs it (STLport 4, see stl.h)
#pragma once
#include "stl.h"
namespace _STL {
struct _Rb_tree_node_base {
	bool _M_color;
	_Rb_tree_node_base *_M_parent, *_M_left, *_M_right; // 0x4, 0x8, 0xC
};
// The functions of the tree that do not depend on the types (_Rb_global in _tree.c): 0x476408, 0x476458, 0x4764A8,
// 0x476EB8. false is red
template<class Dummy> struct _Rb_global {
	static void _Rotate_left(_Rb_tree_node_base *x, _Rb_tree_node_base *&root);
	static void _Rotate_right(_Rb_tree_node_base *x, _Rb_tree_node_base *&root);
	static void _Rebalance(_Rb_tree_node_base *x, _Rb_tree_node_base *&root);
	static _Rb_tree_node_base *_Rebalance_for_erase(_Rb_tree_node_base *z, _Rb_tree_node_base *&root,
		_Rb_tree_node_base *&leftmost, _Rb_tree_node_base *&rightmost);
	static _Rb_tree_node_base *_M_increment(_Rb_tree_node_base *x); // 0x4766A8
	static _Rb_tree_node_base *_M_decrement(_Rb_tree_node_base *x); // 0x476618
	static _Rb_tree_node_base *_S_minimum(_Rb_tree_node_base *x)
	{
		while (x->_M_left != 0)
			x = x->_M_left;
		return x;
	}
	static _Rb_tree_node_base *_S_maximum(_Rb_tree_node_base *x)
	{
		while (x->_M_right != 0)
			x = x->_M_right;
		return x;
	}
};
template<class Dummy> void
_Rb_global<Dummy>::_Rotate_left(_Rb_tree_node_base *x, _Rb_tree_node_base *&root)
{
	_Rb_tree_node_base *y = x->_M_right;
	x->_M_right = y->_M_left;
	if (y->_M_left != 0)
		y->_M_left->_M_parent = x;
	y->_M_parent = x->_M_parent;
	if (x == root)
		root = y;
	else if (x == x->_M_parent->_M_left)
		x->_M_parent->_M_left = y;
	else
		x->_M_parent->_M_right = y;
	y->_M_left = x;
	x->_M_parent = y;
}
template<class Dummy> void
_Rb_global<Dummy>::_Rotate_right(_Rb_tree_node_base *x, _Rb_tree_node_base *&root)
{
	_Rb_tree_node_base *y = x->_M_left;
	x->_M_left = y->_M_right;
	if (y->_M_right != 0)
		y->_M_right->_M_parent = x;
	y->_M_parent = x->_M_parent;
	if (x == root)
		root = y;
	else if (x == x->_M_parent->_M_right)
		x->_M_parent->_M_right = y;
	else
		x->_M_parent->_M_left = y;
	y->_M_right = x;
	x->_M_parent = y;
}
template<class Dummy> void
_Rb_global<Dummy>::_Rebalance(_Rb_tree_node_base *x, _Rb_tree_node_base *&root)
{
	x->_M_color = false;
	while (x != root && x->_M_parent->_M_color == false) {
		if (x->_M_parent == x->_M_parent->_M_parent->_M_left) {
			_Rb_tree_node_base *y = x->_M_parent->_M_parent->_M_right;
			if (y && y->_M_color == false) {
				x->_M_parent->_M_color = true;
				y->_M_color = true;
				x->_M_parent->_M_parent->_M_color = false;
				x = x->_M_parent->_M_parent;
			} else {
				if (x == x->_M_parent->_M_right) {
					x = x->_M_parent;
					_Rotate_left(x, root);
				}
				x->_M_parent->_M_color = true;
				x->_M_parent->_M_parent->_M_color = false;
				_Rotate_right(x->_M_parent->_M_parent, root);
			}
		} else {
			_Rb_tree_node_base *y = x->_M_parent->_M_parent->_M_left;
			if (y && y->_M_color == false) {
				x->_M_parent->_M_color = true;
				y->_M_color = true;
				x->_M_parent->_M_parent->_M_color = false;
				x = x->_M_parent->_M_parent;
			} else {
				if (x == x->_M_parent->_M_left) {
					x = x->_M_parent;
					_Rotate_right(x, root);
				}
				x->_M_parent->_M_color = true;
				x->_M_parent->_M_parent->_M_color = false;
				_Rotate_left(x->_M_parent->_M_parent, root);
			}
		}
	}
	root->_M_color = true;
}
template<class Dummy> _Rb_tree_node_base *
_Rb_global<Dummy>::_Rebalance_for_erase(
	_Rb_tree_node_base *z, _Rb_tree_node_base *&root, _Rb_tree_node_base *&leftmost, _Rb_tree_node_base *&rightmost)
{
	_Rb_tree_node_base *y = z;
	_Rb_tree_node_base *x = 0;
	_Rb_tree_node_base *x_parent = 0;
	if (y->_M_left == 0)
		x = y->_M_right;
	else if (y->_M_right == 0)
		x = y->_M_left;
	else { // two children: y becomes the successor of z
		y = y->_M_right;
		while (y->_M_left != 0)
			y = y->_M_left;
		x = y->_M_right;
	}
	if (y != z) { // y takes the place of z
		z->_M_left->_M_parent = y;
		y->_M_left = z->_M_left;
		if (y != z->_M_right) {
			x_parent = y->_M_parent;
			if (x)
				x->_M_parent = y->_M_parent;
			y->_M_parent->_M_left = x;
			y->_M_right = z->_M_right;
			z->_M_right->_M_parent = y;
		} else
			x_parent = y;
		if (root == z)
			root = y;
		else if (z->_M_parent->_M_left == z)
			z->_M_parent->_M_left = y;
		else
			z->_M_parent->_M_right = y;
		y->_M_parent = z->_M_parent;
		swap(y->_M_color, z->_M_color);
		y = z; // y is the node that goes now
	} else {
		x_parent = y->_M_parent;
		if (x)
			x->_M_parent = y->_M_parent;
		if (root == z)
			root = x;
		else if (z->_M_parent->_M_left == z)
			z->_M_parent->_M_left = x;
		else
			z->_M_parent->_M_right = x;
		if (leftmost == z) {
			if (z->_M_right == 0)
				leftmost = z->_M_parent;
			else
				leftmost = _S_minimum(x);
		}
		if (rightmost == z) {
			if (z->_M_left == 0)
				rightmost = z->_M_parent;
			else
				rightmost = _S_maximum(x);
		}
	}
	if (y->_M_color != false) {
		while (x != root && (x == 0 || x->_M_color == true))
			if (x == x_parent->_M_left) {
				_Rb_tree_node_base *w = x_parent->_M_right;
				if (w->_M_color == false) {
					w->_M_color = true;
					x_parent->_M_color = false;
					_Rotate_left(x_parent, root);
					w = x_parent->_M_right;
				}
				if ((w->_M_left == 0 || w->_M_left->_M_color == true) &&
					(w->_M_right == 0 || w->_M_right->_M_color == true)) {
					w->_M_color = false;
					x = x_parent;
					x_parent = x_parent->_M_parent;
				} else {
					if (w->_M_right == 0 || w->_M_right->_M_color == true) {
						if (w->_M_left)
							w->_M_left->_M_color = true;
						w->_M_color = false;
						_Rotate_right(w, root);
						w = x_parent->_M_right;
					}
					w->_M_color = x_parent->_M_color;
					x_parent->_M_color = true;
					if (w->_M_right)
						w->_M_right->_M_color = true;
					_Rotate_left(x_parent, root);
					break;
				}
			} else {
				_Rb_tree_node_base *w = x_parent->_M_left;
				if (w->_M_color == false) {
					w->_M_color = true;
					x_parent->_M_color = false;
					_Rotate_right(x_parent, root);
					w = x_parent->_M_left;
				}
				if ((w->_M_right == 0 || w->_M_right->_M_color == true) &&
					(w->_M_left == 0 || w->_M_left->_M_color == true)) {
					w->_M_color = false;
					x = x_parent;
					x_parent = x_parent->_M_parent;
				} else {
					if (w->_M_left == 0 || w->_M_left->_M_color == true) {
						if (w->_M_right)
							w->_M_right->_M_color = true;
						w->_M_color = false;
						_Rotate_left(w, root);
						w = x_parent->_M_left;
					}
					w->_M_color = x_parent->_M_color;
					x_parent->_M_color = true;
					if (w->_M_left)
						w->_M_left->_M_color = true;
					_Rotate_right(x_parent, root);
					break;
				}
			}
		if (x)
			x->_M_color = true;
	}
	return y;
}
template<class Dummy> _Rb_tree_node_base *
_Rb_global<Dummy>::_M_increment(_Rb_tree_node_base *x)
{
	if (x->_M_right != 0) {
		x = _S_minimum(x->_M_right);
	} else {
		_Rb_tree_node_base *y = x->_M_parent;
		while (x == y->_M_right) {
			x = y;
			y = y->_M_parent;
		}
		if (x->_M_right != y) // not when the only node is the root
			x = y;
	}
	return x;
}
template<class Dummy> _Rb_tree_node_base *
_Rb_global<Dummy>::_M_decrement(_Rb_tree_node_base *x)
{
	if (x->_M_color == false && x->_M_parent->_M_parent == x) // the header
		x = x->_M_right;
	else if (x->_M_left != 0) {
		x = _S_maximum(x->_M_left);
	} else {
		_Rb_tree_node_base *y = x->_M_parent;
		while (x == y->_M_left) {
			x = y;
			y = y->_M_parent;
		}
		x = y;
	}
	return x;
}
template<class P, class K> struct _Select1st {
	const K &operator()(const P &p) const { return p.first; }
};
template<class V> struct _Rb_tree_node : public _Rb_tree_node_base {
	V _M_value_field;
}; // 0x10
// Only the iterator has a copy constructor of its own (the conversion to const_iterator in STLport): it lies in memory,
// the const_iterator in a register
template<class V> struct _Rb_tree_iterator {
	typedef _Rb_tree_node<V> *_Link_type;
	_Link_type _M_node;
	_Rb_tree_iterator(_Link_type n) : _M_node(n) {}
	_Rb_tree_iterator(const _Rb_tree_iterator &x) : _M_node(x._M_node) {}
	V &operator*() const { return _M_node->_M_value_field; }
	V *operator->() const { return &(operator*()); }
	_Rb_tree_iterator &operator++()
	{
		_M_node = (_Link_type)_Rb_global<bool>::_M_increment(_M_node);
		return *this;
	}
	_Rb_tree_iterator operator++(int)
	{
		_Rb_tree_iterator tmp = *this;
		++*this;
		return tmp;
	}
	_Rb_tree_iterator &operator--()
	{
		_M_node = (_Link_type)_Rb_global<bool>::_M_decrement(_M_node);
		return *this;
	}
	bool operator==(const _Rb_tree_iterator &i) const { return _M_node == i._M_node; }
	bool operator!=(const _Rb_tree_iterator &i) const { return _M_node != i._M_node; }
};
template<class V> struct _Rb_tree_const_iterator {
	typedef _Rb_tree_node<V> *_Link_type;
	_Link_type _M_node;
	_Rb_tree_const_iterator(_Link_type n) : _M_node(n) {}
	const V &operator*() const { return _M_node->_M_value_field; }
	const V *operator->() const { return &(operator*()); }
	bool operator==(_Rb_tree_const_iterator i) const { return _M_node == i._M_node; }
	bool operator!=(_Rb_tree_const_iterator i) const { return _M_node != i._M_node; }
};
template<class V> class _Rb_tree_base {
public:
	typedef _Rb_tree_node<V> *_Link_type;
	int32 _M_allocator;
	_Link_type _M_header; // 0x4: its parent is the root
	_Rb_tree_base(const allocator<V> &) : _M_header(0) { _M_header = allocator<_Rb_tree_node<V> >().allocate(1); }
};
// size 0x10; the members of _Rb_tree are here directly
template<class K, class V> class map : public _Rb_tree_base<pair<const K, V> > {
public:
#ifdef LCS_PC
	using _Rb_tree_base<pair<const K, V> >::_M_header;
#endif
	typedef pair<const K, V> value_type;
	typedef _Rb_tree_node<value_type> *_Link_type;
	typedef _Select1st<value_type, K> _KeyOfValue; // the temporaries are proven by insert_unique
	typedef _Rb_tree_iterator<value_type> iterator;
	typedef _Rb_tree_const_iterator<value_type> const_iterator;
	uint32 _M_node_count;
	less<K> _M_key_compare;
	map() : _Rb_tree_base<value_type>(allocator<value_type>()), _M_node_count(0), _M_key_compare(less<K>())
	{
		_M_header->_M_color = false;
		_M_header->_M_parent = 0;
		_M_header->_M_left = _M_header;
		_M_header->_M_right = _M_header;
	}
	iterator begin() { return iterator((_Link_type)_M_header->_M_left); }
	iterator end() { return iterator(_M_header); }
	const_iterator end() const { return const_iterator(_M_header); }
	uint32 size() const { return _M_node_count; }
	bool empty() const { return _M_node_count == 0; }
	void _M_erase(_Link_type x); // without rebalancing
	void _M_delete_node(_Link_type n)
	{
		if (n)
			__node_alloc::deallocate(n, sizeof(*n));
	}
	void erase(iterator pos)
	{
		_Link_type y = (_Link_type)_Rb_global<bool>::_Rebalance_for_erase(
			pos._M_node, _M_header->_M_parent, _M_header->_M_left, _M_header->_M_right);
		_M_delete_node(y);
		--_M_node_count;
	}
	void erase(iterator first, iterator last)
	{
		if (first == begin() && last == end())
			clear();
		else
			while (first != last)
				erase(first++);
	}
	uint32 erase(const K &k)
	{
		pair<iterator, iterator> p = equal_range(k);
		uint32 n = distance(p.first, p.second);
		erase(p.first, p.second);
		return n;
	}
	iterator lower_bound(const K &k)
	{
		_Link_type y = _M_header;
		_Link_type x = (_Link_type)_M_header->_M_parent;
		while (x != 0)
			if (!_M_key_compare(x->_M_value_field.first, k))
				y = x, x = (_Link_type)x->_M_left;
			else
				x = (_Link_type)x->_M_right;
		return iterator(y);
	}
	iterator upper_bound(const K &k)
	{
		_Link_type y = _M_header;
		_Link_type x = (_Link_type)_M_header->_M_parent;
		while (x != 0)
			if (_M_key_compare(k, x->_M_value_field.first))
				y = x, x = (_Link_type)x->_M_left;
			else
				x = (_Link_type)x->_M_right;
		return iterator(y);
	}
	pair<iterator, iterator> equal_range(const K &k)
	{
		return pair<iterator, iterator>(lower_bound(k), upper_bound(k));
	}
	static value_type &_S_value(_Link_type x) { return x->_M_value_field; }
	static const K &_S_key(_Rb_tree_node_base *x) { return _KeyOfValue()(_S_value((_Link_type)x)); }
	_Link_type _M_create_node(const value_type &v)
	{
		_Link_type n = (_Link_type)__node_alloc::allocate(sizeof(*n));
		_Construct(&n->_M_value_field, v);
		return n;
	}
	iterator _M_insert(_Rb_tree_node_base *x, _Rb_tree_node_base *y, const value_type &v, _Rb_tree_node_base *w = 0);
	pair<iterator, bool> insert_unique(const value_type &v);
	iterator insert_unique(iterator pos, const value_type &v);
	iterator insert(iterator pos, const value_type &v) { return insert_unique(pos, v); }
	V &operator[](const K &k)
	{
		iterator i = lower_bound(k);
		if (i == end() || _M_key_compare(k, (*i).first))
			i = insert(i, value_type(k, V()));
		return (*i).second;
	}
	void clear()
	{
		if (_M_node_count != 0) {
			_M_erase((_Link_type)_M_header->_M_parent);
			_M_header->_M_left = _M_header;
			_M_header->_M_parent = 0;
			_M_header->_M_right = _M_header;
			_M_node_count = 0;
		}
	}
	// what the destructor does (not one here: gNetGame has none in our source)
	void _M_destroy()
	{
		clear();
		_M_delete_node(_M_header);
	}
	const_iterator find(const K &k) const
	{
		_Link_type y = _M_header;
		_Link_type x = (_Link_type)_M_header->_M_parent;
		while (x != 0)
			if (!_M_key_compare(x->_M_value_field.first, k))
				y = x, x = (_Link_type)x->_M_left;
			else
				x = (_Link_type)x->_M_right;
		const_iterator last = end();
		if (y == _M_header || _M_key_compare(k, y->_M_value_field.first))
			y = last._M_node;
		return const_iterator(y);
	}
};
// the left side when w is nil and x is not, or else the right side when w is not nil
template<class K, class V> typename map<K, V>::iterator
map<K, V>::_M_insert(_Rb_tree_node_base *x_, _Rb_tree_node_base *y_, const value_type &v, _Rb_tree_node_base *w_)
{
	_Link_type w = (_Link_type)w_;
	_Link_type x = (_Link_type)x_;
	_Link_type y = (_Link_type)y_;
	_Link_type z;
	if (y == _M_header || (w == 0 && (x != 0 || _M_key_compare(_KeyOfValue()(v), _S_key(y))))) {
		z = _M_create_node(v);
		y->_M_left = z;
		if (y == _M_header) {
			_M_header->_M_parent = z;
			_M_header->_M_right = z;
		} else if (y == _M_header->_M_left)
			_M_header->_M_left = z;
	} else {
		z = _M_create_node(v);
		y->_M_right = z;
		if (y == _M_header->_M_right)
			_M_header->_M_right = z;
	}
	z->_M_parent = y;
	z->_M_left = 0;
	z->_M_right = 0;
	_Rb_global<bool>::_Rebalance(z, _M_header->_M_parent);
	++_M_node_count;
	return iterator(z);
}
template<class K, class V> pair<typename map<K, V>::iterator, bool>
map<K, V>::insert_unique(const value_type &v)
{
	_Link_type y = _M_header;
	_Link_type x = (_Link_type)_M_header->_M_parent;
	bool comp = true;
	while (x != 0) {
		y = x;
		comp = _M_key_compare(_KeyOfValue()(v), _S_key(x));
		x = comp ? (_Link_type)x->_M_left : (_Link_type)x->_M_right;
	}
	iterator j = iterator(y);
	if (comp)
		if (j == begin())
			return pair<iterator, bool>(_M_insert(y, y, v), true);
		else
			--j;
	if (_M_key_compare(_S_key(j._M_node), _KeyOfValue()(v)))
		return pair<iterator, bool>(_M_insert(x, y, v), true);
	return pair<iterator, bool>(j, false);
}
// pos is a hint: the new node stands beside it when that is right
template<class K, class V> typename map<K, V>::iterator
map<K, V>::insert_unique(iterator pos, const value_type &v)
{
	if (pos._M_node == _M_header->_M_left) { // begin()
		if (size() <= 0)
			return insert_unique(v).first;
		if (_M_key_compare(_KeyOfValue()(v), _S_key(pos._M_node)))
			return _M_insert(pos._M_node, pos._M_node, v);
		else {
			bool comp_pos_v = _M_key_compare(_S_key(pos._M_node), _KeyOfValue()(v));
			if (comp_pos_v == false)
				return pos;
			iterator after = pos;
			++after;
			if (after._M_node == _M_header) // the only one
				return _M_insert(0, pos._M_node, v, pos._M_node);
			if (_M_key_compare(_KeyOfValue()(v), _S_key(after._M_node))) {
				if (pos._M_node->_M_right == 0)
					return _M_insert(0, pos._M_node, v, pos._M_node);
				else
					return _M_insert(after._M_node, after._M_node, v);
			} else
				return insert_unique(v).first;
		}
	} else if (pos._M_node == _M_header) { // end()
		if (_M_key_compare(_S_key(_M_header->_M_right), _KeyOfValue()(v)))
			return _M_insert(0, _M_header->_M_right, v, pos._M_node);
		else
			return insert_unique(v).first;
	} else {
		iterator before = pos;
		--before;
		bool comp_v_pos = _M_key_compare(_KeyOfValue()(v), _S_key(pos._M_node));
		if (comp_v_pos && _M_key_compare(_S_key(before._M_node), _KeyOfValue()(v))) {
			if (before._M_node->_M_right == 0)
				return _M_insert(0, before._M_node, v, before._M_node);
			else
				return _M_insert(pos._M_node, pos._M_node, v);
		} else {
			iterator after = pos;
			++after;
			bool comp_pos_v = !comp_v_pos;
			if (!comp_v_pos)
				comp_pos_v = _M_key_compare(_S_key(pos._M_node), _KeyOfValue()(v));
			if (!comp_v_pos && comp_pos_v &&
				(after._M_node == _M_header || _M_key_compare(_KeyOfValue()(v), _S_key(after._M_node)))) {
				if (pos._M_node->_M_right == 0)
					return _M_insert(0, pos._M_node, v, pos._M_node);
				else
					return _M_insert(after._M_node, after._M_node, v);
			} else {
				if (comp_v_pos == comp_pos_v)
					return pos;
				else
					return insert_unique(v).first;
			}
		}
	}
}
template<class K, class V> void
map<K, V>::_M_erase(_Link_type x)
{
	while (x != 0) {
		_M_erase((_Link_type)x->_M_right);
		_Link_type y = (_Link_type)x->_M_left;
		_M_delete_node(x);
		x = y;
	}
}
}
