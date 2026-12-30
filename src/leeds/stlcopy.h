// std::copy of STLport 4 in its full depth (the short form is in stl.h). The levels and their empty tag classes leave
// nothing in the machine code but the order of the spill slots: the compiler's table of common expressions grows with
// the number of instructions before the optimisation, and the addresses found with it are numbered in the order of that
// table. Proven by the network states: 0x3A3330, 0x399530
#pragma once
#include "stl.h"
namespace _STL {
struct random_access_iterator_tag {};
template<class In> struct iterator_traits {};
template<class T> struct iterator_traits<T *> {
	typedef random_access_iterator_tag iterator_category;
	typedef T value_type;
	typedef int difference_type;
};
// special version with __false_type: CColPoint in netped.h
template<class T> struct __trivial_assignment {
	typedef __true_type type;
};
template<class In, class Out> struct _BothPtrType {
	typedef __true_type _Answer;
	static _Answer _Ret() { return _Answer(); }
};
template<class T1, class T2> struct _OKToMemCpy {
	typedef __false_type _Type;
	static _Type _Ret() { return _Type(); }
};
template<class T> struct _OKToMemCpy<T, T> {
	typedef typename __trivial_assignment<T>::type _Type;
	static _Type _Ret() { return _Type(); }
};
template<class T1, class T2> inline _OKToMemCpy<T1, T2>
_IsOKToMemCpy(T1 *, T2 *)
{
	return _OKToMemCpy<T1, T2>();
}
template<class In, class Out, class D> inline Out
__copy(In first, In last, Out result, const random_access_iterator_tag &, D *)
{
	for (D n = last - first; n > 0; --n) {
		*result = *first;
		++first;
		++result;
	}
	return result;
}
inline void *
__copy_trivial(const void *first, const void *last, void *result)
{
	return last == first ? result
						 : (char *)memmove(result, first, (const char *)last - (const char *)first) +
			((const char *)last - (const char *)first);
}
template<class In, class Out> inline Out
__copy_ptrs(In first, In last, Out result, const __false_type &)
{
	return __copy(first, last, result, typename iterator_traits<In>::iterator_category(),
		(typename iterator_traits<In>::difference_type *)0);
}
template<class In, class Out> inline Out
__copy_ptrs(In first, In last, Out result, const __true_type &)
{
	return (Out)__copy_trivial((const void *)first, (const void *)last, (void *)result);
}
template<class In, class Out> inline Out
__copy_aux(In first, In last, Out result, const __true_type &)
{
	return __copy_ptrs(first, last, result,
		_IsOKToMemCpy((typename iterator_traits<In>::value_type *)0, (typename iterator_traits<Out>::value_type *)0)
			._Ret());
}
template<class In, class Out> inline Out
copy(In first, In last, Out result)
{
	return __copy_aux(first, last, result, _BothPtrType<In, Out>::_Ret());
}
}
