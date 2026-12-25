// Algorithms of STLport 4 that few files need (see stl.h), and the function objects of boost that are given to them
#pragma once
#include "stlcopy.h"
namespace _STL {
	template<class T, class U> T *find(T *first, T *last, const U &val)	// a function (0x474498, 0x479C58)
	{
		for(int32 count = (last - first) >> 2; count > 0; --count){
			if(*first == val) goto found;
			++first;
			if(*first == val) goto found;
			++first;
			if(*first == val) goto found;
			++first;
			if(*first == val) goto found;
			++first;
		}
		switch(last - first){
		case 3:
			if(*first == val) goto found;
			++first;
		case 2:
			if(*first == val) goto found;
			++first;
		case 1:
			if(*first == val){
			found:
				return first;
			}
		case 0:
		default:
			return last;
		}
	}
	template<class T, class F> inline T *__find_if(T *first, T *last, F pred, const random_access_iterator_tag &)
	{
		for(int32 count = (last - first) >> 2; count > 0; --count){
			if(pred(*first)) return first;
			++first;
			if(pred(*first)) return first;
			++first;
			if(pred(*first)) return first;
			++first;
			if(pred(*first)) return first;
			++first;
		}
		switch(last - first){
		case 3:
			if(pred(*first)) return first;
			++first;
		case 2:
			if(pred(*first)) return first;
			++first;
		case 1:
			if(pred(*first)) return first;
		case 0:
		default:
			return last;
		}
	}
	template<class T, class F> T *find_if(T *first, T *last, F pred) { return __find_if(first, last, pred, random_access_iterator_tag()); }	// a function (0x474598)
	template<class T, class U> inline T *remove_copy(T *first, T *last, T *result, const U &val)
	{
		for(; first != last; ++first)
			if(!(*first == val)){
				*result = *first;
				++result;
			}
		return result;
	}
	template<class T, class U> inline T *remove(T *first, T *last, const U &val)
	{
		first = find(first, last, val);
		if(first == last)
			return first;
		T *next = first;
		return remove_copy(++next, last, first, val);
	}
}
namespace boost {
	template<class R, class T> struct mf0 {
		R (T::*f_)();
		explicit mf0(R (T::*f)()) : f_(f) {}
		R operator()(T *p) const { return (p->*f_)(); }
	};
	template<class R, class T> mf0<R, T> mem_fn(R (T::*f)()) { return mf0<R, T>(f); }	// a function (0x479C20)

	template<int I> struct arg {};
	template<class T> struct value { T t_; value(const T &t) : t_(t) {} };
	template<class A1, class A2> struct list2 { A1 a1_; A2 a2_; list2(A1 a1, A2 a2) : a1_(a1), a2_(a2) {} };
	template<class R, class F, class A1> struct bind_t {	// first argument fixed, the second is that of the call
		F f_;
		list2<value<A1>, arg<1> > l_;
		bind_t(F f, const list2<value<A1>, arg<1> > &l) : f_(f), l_(l) {}
		template<class T> R operator()(T &x) { return f_(l_.a1_.t_, x); }
	};
	template<class R, class B1, class B2, class A1> bind_t<R, R (*)(B1, B2), A1> bind(R (*f)(B1, B2), A1 a1, arg<1> a2)	// a function (0x474568)
	{
		return bind_t<R, R (*)(B1, B2), A1>(f, list2<value<A1>, arg<1> >(a1, a2));
	}
}
