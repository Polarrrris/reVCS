// std::deque of STLport 4 (see stl.h), used by the queues of the network game. The buffers have 256 bytes.
#pragma once
#include "stl.h"
namespace _STL {
template<class A, class B> inline bool
operator<(const pair<A, B> &x, const pair<A, B> &y)
{
	return x.first < y.first || (!(y.first < x.first) && x.second < y.second);
}
template<class A, class B> inline bool
operator>=(const pair<A, B> &x, const pair<A, B> &y)
{
	return !(x < y);
}

template<class T> struct _Deque_iterator_base {
	enum { _S_buffer = sizeof(T) < 256 ? 256 / sizeof(T) : 1 };
	T *_M_cur, *_M_first, *_M_last;
	T **_M_node;
	_Deque_iterator_base() : _M_cur(0), _M_first(0), _M_last(0), _M_node(0) {}
	int32 _M_subtract(const _Deque_iterator_base &x) const
	{
		return int32(_S_buffer) * (_M_node - x._M_node - 1) + (_M_cur - _M_first) + (x._M_last - x._M_cur);
	}
	void _M_set_node(T **node) { _M_last = (_M_first = *(_M_node = node)) + int32(_S_buffer); }
	void _M_increment()
	{
		if (++_M_cur == _M_last) {
			_M_set_node(_M_node + 1);
			_M_cur = _M_first;
		}
	}
	void _M_decrement()
	{
		if (_M_cur == _M_first) {
			_M_set_node(_M_node - 1);
			_M_cur = _M_last;
		}
		--_M_cur;
	}
	void _M_advance(int32 n)
	{
		int32 offset = n + (_M_cur - _M_first);
		if (offset >= 0 && offset < int32(_S_buffer))
			_M_cur += n;
		else {
			int32 node_offset = offset > 0 ? offset / int32(_S_buffer) : -int32((-offset - 1) / int32(_S_buffer)) - 1;
			_M_set_node(_M_node + node_offset);
			_M_cur = _M_first + (offset - node_offset * int32(_S_buffer));
		}
	}
};
template<class T> struct _Deque_iterator : public _Deque_iterator_base<T> {
	_Deque_iterator() {}
	_Deque_iterator(const _Deque_iterator &x) : _Deque_iterator_base<T>(x) {}
	T &operator*() const { return *this->_M_cur; }
	T *operator->() const { return &(operator*()); }
	int32 operator-(const _Deque_iterator &x) const { return this->_M_subtract(x); }
	_Deque_iterator &operator++()
	{
		this->_M_increment();
		return *this;
	}
	_Deque_iterator operator++(int)
	{
		_Deque_iterator tmp = *this;
		this->_M_increment();
		return tmp;
	}
	_Deque_iterator &operator--()
	{
		this->_M_decrement();
		return *this;
	}
	_Deque_iterator &operator+=(int32 n)
	{
		this->_M_advance(n);
		return *this;
	}
	_Deque_iterator operator+(int32 n) const
	{
		_Deque_iterator tmp = *this;
		return tmp += n;
	}
	_Deque_iterator &operator-=(int32 n) { return *this += -n; }
	_Deque_iterator operator-(int32 n) const
	{
		_Deque_iterator tmp = *this;
		return tmp -= n;
	}
	T &operator[](int32 n) const { return *(*this + n); }
};
template<class T> inline bool
operator==(const _Deque_iterator<T> &x, const _Deque_iterator<T> &y)
{
	return x._M_cur == y._M_cur;
}
template<class T> inline bool
operator!=(const _Deque_iterator<T> &x, const _Deque_iterator<T> &y)
{
	return x._M_cur != y._M_cur;
}

struct _Iterator_tag {}; // std::iterator: an empty base class
template<class I, class T> class reverse_iterator : public _Iterator_tag {
protected:
	I current;
public:
	explicit reverse_iterator(I x) : current(x) {}
	reverse_iterator(const reverse_iterator &x) : current(x.current) {}
	I base() const { return current; }
	T &operator*() const
	{
		I tmp = current;
		return *--tmp;
	}
	T *operator->() const { return &(operator*()); }
	reverse_iterator &operator++()
	{
		--current;
		return *this;
	}
	reverse_iterator operator++(int)
	{
		reverse_iterator tmp = *this;
		--current;
		return tmp;
	}
	reverse_iterator &operator--()
	{
		++current;
		return *this;
	}
	reverse_iterator operator+(int32 n) const { return reverse_iterator(current - n); }
};
template<class I, class T> inline bool
operator==(const reverse_iterator<I, T> &x, const reverse_iterator<I, T> &y)
{
	return x.base() == y.base();
}
template<class I, class T> inline bool
operator!=(const reverse_iterator<I, T> &x, const reverse_iterator<I, T> &y)
{
	return !(x == y);
}

template<class T> inline void
__destroy_aux(_Deque_iterator<T> first, _Deque_iterator<T> last, const __false_type &)
{
	for (; first != last; ++first)
		_Destroy(&*first);
}
template<class T> inline void
__destroy(_Deque_iterator<T> first, _Deque_iterator<T> last, T *)
{
	__destroy_aux(first, last, __false_type());
}
template<class T> inline void
_Destroy(_Deque_iterator<T> first, _Deque_iterator<T> last)
{
	__destroy(first, last, (T *)0);
}

template<class I, class R> inline R
__uninitialized_copy(I first, I last, R result, const __false_type &)
{
	int32 unused[8]; //! FAKE: 0x20 bytes of the stack that the original leaves free here
	R cur = result;
	for (; first != last; ++first, ++cur)
		_Construct(&*cur, *first);
	return cur;
}

template<class T> inline _Deque_iterator<T>
__copy(_Deque_iterator<T> first, _Deque_iterator<T> last, _Deque_iterator<T> result, int32 *)
{
	for (int32 n = last - first; n > 0; --n) {
		*result = *first;
		++first;
		++result;
	}
	return result;
}
template<class T> inline _Deque_iterator<T>
__copy_aux(_Deque_iterator<T> first, _Deque_iterator<T> last, _Deque_iterator<T> result, const __false_type &)
{
	return __copy(first, last, result, (int32 *)0);
}
template<class T> inline _Deque_iterator<T>
copy(_Deque_iterator<T> first, _Deque_iterator<T> last, _Deque_iterator<T> result)
{
	return __copy_aux(first, last, result, __false_type());
}
template<class T> inline _Deque_iterator<T>
__copy_backward(_Deque_iterator<T> first, _Deque_iterator<T> last, _Deque_iterator<T> result, int32 *)
{
	for (int32 n = last - first; n > 0; --n)
		*--result = *--last;
	return result;
}
template<class T> inline _Deque_iterator<T>
__copy_backward_aux(_Deque_iterator<T> first, _Deque_iterator<T> last, _Deque_iterator<T> result, const __false_type &)
{
	return __copy_backward(first, last, result, (int32 *)0);
}
template<class T> inline _Deque_iterator<T>
copy_backward(_Deque_iterator<T> first, _Deque_iterator<T> last, _Deque_iterator<T> result)
{
	return __copy_backward_aux(first, last, result, __false_type());
}
template<class T> inline T *
copy_backward(const T *first, const T *last, T *result)
{
	const int32 n = (const char *)last - (const char *)first;
	if (n > 0)
		memmove((char *)result - n, first, n);
	return (T *)((char *)result - n);
}

template<class T> inline T **
copy(T **first, T **last, T **result)
{
	if (last != first)
		memmove(result, first, (const char *)last - (const char *)first);
	return result + (last - first);
}
template<class T> inline void
__destroy_aux(T *first, T *last, const __false_type &, int32)
{
	for (; first != last; ++first)
		_Destroy(first);
}
template<class T> inline void
__destroy(T *first, T *last, T *)
{
	__destroy_aux(first, last, __false_type(), 0);
}
template<class T> inline void
_Destroy_range(T *first, T *last)
{
	__destroy(first, last, (T *)0);
}

template<class T> class _Deque_base {
public:
	typedef _Deque_iterator<T> iterator;
	iterator _M_start, _M_finish;
	_STL_alloc_proxy<T **, T *, allocator<T *> > _M_map;
	_STL_alloc_proxy<uint32, T, allocator<T> > _M_map_size;
	static uint32 buffer_size() { return sizeof(T) < 256 ? 256 / sizeof(T) : 1; }
	_Deque_base(const allocator<T> &a, uint32 n)
		: _M_start(), _M_finish(), _M_map(__stl_alloc_create(a, (T **)0), (T **)0), _M_map_size(a, (uint32)0)
	{
		_M_initialize_map(n);
	}
	~_Deque_base();
	void _M_initialize_map(uint32 n);
	void _M_create_nodes(T **first, T **last);
	void _M_destroy_nodes(T **first, T **last);
};
template<class T> void
_Deque_base<T>::_M_create_nodes(T **first, T **last)
{
	for (T **cur = first; cur < last; ++cur)
		*cur = _M_map_size.allocate(buffer_size());
}
template<class T> void
_Deque_base<T>::_M_destroy_nodes(T **first, T **last)
{
	for (T **n = first; n < last; ++n)
		_M_map_size.deallocate(*n, buffer_size());
}
template<class T> void
_Deque_base<T>::_M_initialize_map(uint32 n)
{
	uint32 num_nodes = n / buffer_size() + 1;
	_M_map_size._M_data = max((uint32)8, num_nodes + 2);
	_M_map._M_data = _M_map.allocate(_M_map_size._M_data);
	T **nstart = _M_map._M_data + (_M_map_size._M_data - num_nodes) / 2;
	T **nfinish = nstart + num_nodes;
	_M_create_nodes(nstart, nfinish);
	_M_start._M_set_node(nstart);
	_M_finish._M_set_node(nfinish - 1);
	_M_start._M_cur = _M_start._M_first;
	_M_finish._M_cur = _M_finish._M_first + n % buffer_size();
}
template<class T> _Deque_base<T>::~_Deque_base()
{
	if (_M_map._M_data) {
		_M_destroy_nodes(_M_start._M_node, _M_finish._M_node + 1);
		_M_map.deallocate(_M_map._M_data, _M_map_size._M_data);
	}
}

template<class T> class deque : public _Deque_base<T> {
public:
#ifdef LCS_PC
	using _Deque_base<T>::_M_start;
	using _Deque_base<T>::_M_finish;
	using _Deque_base<T>::_M_map;
	using _Deque_base<T>::_M_map_size;
	using _Deque_base<T>::buffer_size;
	using _Deque_base<T>::_M_destroy_nodes;
#endif
	typedef _Deque_iterator<T> iterator;
	typedef _STL::reverse_iterator<iterator, T> reverse_iterator;
	deque(const allocator<T> &a = allocator<T>()) : _Deque_base<T>(a, 0) {}
	deque(const deque &x) : _Deque_base<T>(allocator<T>(), x.size())
	{
		__uninitialized_copy(x._M_start, x._M_finish, _M_start, __false_type());
	}
	~deque() { _Destroy(_M_start, _M_finish); }
	iterator begin() { return _M_start; }
	iterator end() { return _M_finish; }
	reverse_iterator rbegin() { return reverse_iterator(_M_finish); }
	reverse_iterator rend() { return reverse_iterator(_M_start); }
	T &front() { return *_M_start; }
	T &back()
	{
		iterator tmp = _M_finish;
		--tmp;
		return *tmp;
	}
	uint32 size() const { return _M_finish - _M_start; }
	bool empty() const { return _M_finish == _M_start; }
	void push_back(const T &t)
	{
		if (_M_finish._M_cur != _M_finish._M_last - 1) {
			_Construct(_M_finish._M_cur, t);
			++_M_finish._M_cur;
		} else
			_M_push_back_aux(t);
	}
	void push_front(const T &t)
	{
		if (_M_start._M_cur != _M_start._M_first) {
			_Construct(_M_start._M_cur - 1, t);
			--_M_start._M_cur;
		} else
			_M_push_front_aux(t);
	}
	void pop_front()
	{
		_Destroy(_M_start._M_cur);
		if (_M_start._M_cur != _M_start._M_last - 1)
			++_M_start._M_cur;
		else
			_M_pop_front_aux();
	}
	iterator insert(iterator position, const T &x)
	{
		if (position._M_cur == _M_start._M_cur) {
			push_front(x);
			return _M_start;
		} else if (position._M_cur == _M_finish._M_cur) {
			push_back(x);
			iterator tmp = _M_finish;
			--tmp;
			return tmp;
		} else
			return _M_insert_aux(position, x);
	}
	iterator erase(iterator first, iterator last);
	void clear();
	void _M_push_back_aux(const T &t);
	void _M_push_front_aux(const T &t);
	void _M_pop_front_aux();
	iterator _M_insert_aux_prepare(iterator pos);
	iterator _M_insert_aux(iterator pos, const T &x);
	void _M_reserve_map_at_back(uint32 n = 1)
	{
		if (n + 1 > _M_map_size._M_data - (_M_finish._M_node - _M_map._M_data))
			_M_reallocate_map(n, false);
	}
	void _M_reserve_map_at_front(uint32 n = 1)
	{
		if (n > uint32(_M_start._M_node - _M_map._M_data))
			_M_reallocate_map(n, true);
	}
	void _M_reallocate_map(uint32 n, bool at_front);
};
template<class T> void
deque<T>::_M_pop_front_aux()
{
	_M_map_size.deallocate(_M_start._M_first, buffer_size());
	_M_start._M_set_node(_M_start._M_node + 1);
	_M_start._M_cur = _M_start._M_first;
}
template<class T> void
deque<T>::clear()
{
	for (T **node = _M_start._M_node + 1; node < _M_finish._M_node; ++node) {
		_Destroy_range(*node, *node + buffer_size());
		_M_map_size.deallocate(*node, buffer_size());
	}
	if (_M_start._M_node != _M_finish._M_node) {
		_Destroy_range(_M_start._M_cur, _M_start._M_last);
		_Destroy_range(_M_finish._M_first, _M_finish._M_cur);
		_M_map_size.deallocate(_M_finish._M_first, buffer_size());
	} else
		_Destroy_range(_M_start._M_cur, _M_finish._M_cur);
	_M_finish = _M_start;
}
template<class T> void
deque<T>::_M_reallocate_map(uint32 n, bool at_front)
{
	uint32 old_num_nodes = _M_finish._M_node - _M_start._M_node + 1;
	uint32 new_num_nodes = old_num_nodes + n;
	T **new_nstart;
	if (_M_map_size._M_data > 2 * new_num_nodes) {
		new_nstart = _M_map._M_data + (_M_map_size._M_data - new_num_nodes) / 2 + (at_front ? n : 0);
		if (new_nstart < _M_start._M_node)
			copy(_M_start._M_node, _M_finish._M_node + 1, new_nstart);
		else
			copy_backward(_M_start._M_node, _M_finish._M_node + 1, new_nstart + old_num_nodes);
	} else {
		uint32 new_map_size = _M_map_size._M_data + max((uint32)_M_map_size._M_data, n) + 2;
		T **new_map = _M_map.allocate(new_map_size);
		new_nstart = new_map + (new_map_size - new_num_nodes) / 2 + (at_front ? n : 0);
		copy(_M_start._M_node, _M_finish._M_node + 1, new_nstart);
		_M_map.deallocate(_M_map._M_data, _M_map_size._M_data);
		_M_map._M_data = new_map;
		_M_map_size._M_data = new_map_size;
	}
	_M_start._M_set_node(new_nstart);
	_M_finish._M_set_node(new_nstart + old_num_nodes - 1);
}
template<class T> void
deque<T>::_M_push_front_aux(const T &t)
{
	T t_copy = t;
	_M_reserve_map_at_front();
	*(_M_start._M_node - 1) = _M_map_size.allocate(buffer_size());
	_M_start._M_set_node(_M_start._M_node - 1);
	_M_start._M_cur = _M_start._M_last - 1;
	_Construct(_M_start._M_cur, t_copy);
}
template<class T> void
deque<T>::_M_push_back_aux(const T &t)
{
	T t_copy = t;
	_M_reserve_map_at_back();
	*(_M_finish._M_node + 1) = _M_map_size.allocate(buffer_size());
	_Construct(_M_finish._M_cur, t_copy);
	_M_finish._M_set_node(_M_finish._M_node + 1);
	_M_finish._M_cur = _M_finish._M_first;
}
template<class T> _Deque_iterator<T>
deque<T>::_M_insert_aux_prepare(iterator pos)
{
	int32 index = pos - _M_start;
	if (index < int32(size() / 2)) {
		push_front(front());
		iterator front1 = _M_start;
		++front1;
		iterator front2 = front1;
		++front2;
		pos = _M_start + index;
		iterator pos1 = pos;
		++pos1;
		copy(front2, pos1, front1);
	} else {
		push_back(back());
		iterator back1 = _M_finish;
		--back1;
		iterator back2 = back1;
		--back2;
		pos = _M_start + index;
		copy_backward(pos, back2, back1);
	}
	return pos;
}
template<class T> _Deque_iterator<T>
deque<T>::_M_insert_aux(iterator pos, const T &x)
{
	T x_copy = x;
	pos = _M_insert_aux_prepare(pos);
	*pos = x_copy;
	return pos;
}
template<class T> _Deque_iterator<T>
deque<T>::erase(iterator first, iterator last)
{
	if (first == _M_start && last == _M_finish) {
		clear();
		return _M_finish;
	} else {
		int32 n = last - first;
		int32 elems_before = first - _M_start;
		if (elems_before < int32(size() - n) / 2) {
			copy_backward(_M_start, first, last);
			iterator new_start = _M_start + n;
			_Destroy(_M_start, new_start);
			_M_destroy_nodes(_M_start._M_node, new_start._M_node);
			_M_start = new_start;
		} else {
			copy(last, _M_finish, first);
			iterator new_finish = _M_finish - n;
			_Destroy(new_finish, _M_finish);
			_M_destroy_nodes(new_finish._M_node + 1, _M_finish._M_node + 1);
			_M_finish = new_finish;
		}
		return _M_start + elems_before;
	}
}
}
