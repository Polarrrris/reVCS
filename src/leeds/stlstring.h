// basic_string of STLport 4 as the headers of VCS contain it (new in VCS: menu, statistics, texts of the preferences)
#pragma once
#include "stl.h"
extern "C" void *memcpy(void *dst, const void *src, size_t n);
extern "C" size_t strlen(const char *s);
extern "C" int memcmp(const void *a, const void *b, size_t n);
namespace _STL {
template<class T> struct char_traits {
	static size_t length(const T *s) { return strlen(s); }
	static void assign(T &a, const T &b) { a = b; }
	static int compare(const T *a, const T *b, size_t n) { return memcmp(a, b, n); }
	static T *copy(T *a, const T *b, size_t n) { return n == 0 ? a : (T *)memcpy(a, b, n * sizeof(T)); }
	static T *move(T *a, const T *b, size_t n) { return n == 0 ? a : (T *)memmove(a, b, n * sizeof(T)); }
};
template<class T> inline int32
distance(const T *const &first, const T *const &last)
{
	return last - first;
}
template<class T> class _String_base {
public:
	T *_M_start, *_M_finish;
	_STL_alloc_proxy<T *, T, allocator<T> > _M_end_of_storage; // 0x8, the pointer at 0xC

	_String_base(const allocator<T> &a) : _M_start(0), _M_finish(0), _M_end_of_storage(a, (T *)0) {}
	~_String_base() { _M_deallocate_block(); }
	size_t max_size() const { return size_t(-1) / sizeof(T) - 1; }
	void _M_allocate_block(size_t n); // 0x470ff0
	void _M_deallocate_block() { _M_end_of_storage.deallocate(_M_start, _M_end_of_storage._M_data - _M_start); }
	void _M_throw_length_error() const;
};
template<class T> void
_String_base<T>::_M_allocate_block(size_t n)
{
	if (n <= max_size() + 1 && n > 0) {
		_M_start = _M_end_of_storage.allocate(n);
		_M_finish = _M_start;
		_M_end_of_storage._M_data = _M_start + n;
	} else
		_M_throw_length_error();
}
template<class T> void
_String_base<T>::_M_throw_length_error() const
{
	puts("basic_string");
	abort();
}
template<class T> class basic_string : protected _String_base<T> {
public:
	typedef T *iterator;
	typedef const T *const_iterator;
	typedef char_traits<T> traits;
	// the old compiler looks into the base by itself
	PC_ONLY(using _String_base<T>::_M_start; using _String_base<T>::_M_finish;
		using _String_base<T>::_M_end_of_storage;)
	PC_ONLY(using _String_base<T>::max_size; using _String_base<T>::_M_allocate_block;
		using _String_base<T>::_M_deallocate_block; using _String_base<T>::_M_throw_length_error;)

	basic_string(); // 0x474258
	basic_string(const basic_string &s); // 0x4710f8
	basic_string(const T *s, const allocator<T> &a = allocator<T>()); // 0x471070
	~basic_string() {}
	basic_string &operator=(const basic_string &s)
	{
		if (&s != this)
			assign(s.begin(), s.end());
		return *this;
	}
	basic_string &operator=(const T *s) { return assignChars(s, s + traits::length(s)); }

	const_iterator begin() const { return _M_start; }
	const_iterator end() const { return _M_finish; }
	size_t size() const { return _M_finish - _M_start; }
	size_t capacity() const { return (_M_end_of_storage._M_data - _M_start) - 1; }
	bool empty() const { return _M_start == _M_finish; }
	const T *c_str() const { return _M_start; }

	// the version for any iterators
	basic_string &assign(const T *first, const T *last)
	{
		T *cur = _M_start;
		while (first != last && cur != _M_finish) {
			traits::assign(*cur, *first);
			++first;
			++cur;
		}
		if (first == last)
			erase(cur, _M_finish);
		else
			append(first, last);
		return *this;
	}
	// the version for const T *
	basic_string &assignChars(const T *first, const T *last)
	{
		const int32 n = last - first;
		if ((size_t)n <= size()) {
			traits::copy(_M_start, first, n);
			erase(_M_start + n, _M_finish);
		} else {
			traits::copy(_M_start, first, size());
			append(first + size(), last);
		}
		return *this;
	}
	iterator erase(T *first, T *last)
	{
		if (first != last) {
			traits::move(first, last, (_M_finish - last) + 1);
			_M_finish = _M_finish - (last - first);
		}
		return first;
	}
	basic_string &append(const T *first, const T *last)
	{
		if (first != last) {
			const size_t old_size = size();
			int32 n = distance(first, last);
			if ((size_t)n > max_size() || old_size > max_size() - (size_t)n)
				_M_throw_length_error();
			if (old_size + n > capacity()) {
				const size_t len = old_size + max(old_size, (size_t)n) + 1;
				T *new_start = _M_end_of_storage.allocate(len);
				T *new_finish = new_start;
				new_finish = __copy_trivial((const T *)_M_start, (const T *)_M_finish, new_start);
				new_finish = __copy_trivial(first, last, new_finish);
				_M_construct_null(new_finish);
				_M_deallocate_block();
				_M_start = new_start;
				_M_finish = new_finish;
				_M_end_of_storage._M_data = new_start + len;
			} else {
				const T *f1 = first;
				++f1;
				__copy_trivial(f1, last, _M_finish + 1);
				_M_construct_null(_M_finish + n);
				traits::assign(*_M_finish, *first);
				_M_finish += n;
			}
		}
		return *this;
	}
private:
	void _M_construct_null(T *p) { *p = T(0); }
	void _M_terminate_string() { _M_construct_null(_M_finish); }
	void _M_range_initialize(const T *f, const T *l)
	{
		_M_allocate_block((l - f) + 1);
		_M_finish = __copy_trivial(f, l, _M_start);
		_M_terminate_string();
	}
};
template<class T> basic_string<T>::basic_string() : _String_base<T>(allocator<T>())
{
	_M_start = _M_end_of_storage.allocate(8);
	_M_finish = _M_start;
	_M_end_of_storage._M_data = _M_start + 8;
	_M_terminate_string();
}
template<class T> basic_string<T>::basic_string(const basic_string<T> &s) : _String_base<T>(allocator<T>())
{
	_M_range_initialize(s._M_start, s._M_finish);
}
template<class T> basic_string<T>::basic_string(const T *s, const allocator<T> &a) : _String_base<T>(a)
{
	_M_range_initialize(s, s + traits::length(s));
}
template<class T> inline bool
operator==(const basic_string<T> &x, const T *s)
{
	size_t n = char_traits<T>::length(s);
	return x.size() == n && char_traits<T>::compare(x.c_str(), s, n) == 0;
}
typedef basic_string<char> string;
template<> struct __type_traits<string> {
	typedef __false_type is_trivial;
};
}
