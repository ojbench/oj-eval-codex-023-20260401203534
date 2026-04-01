#ifndef SJTU_DEQUE_HPP
#define SJTU_DEQUE_HPP

#include <cstddef>
#include <new>
#include <utility>
#include "exceptions.hpp"

namespace sjtu {

template <class T> class deque {
private:
  T *buf = nullptr;
  size_t cap = 0;
  size_t n = 0;
  size_t head = 0; // logical index 0 is at (head % cap)

  static size_t next_pow2(size_t x){ size_t p=1; while(p<x) p<<=1; return p; }
  size_t phys(size_t i) const { return (head + i) % cap; }

  void destroy_range(size_t l, size_t r){
    for(size_t i=l;i<r;i++) buf[phys(i)].~T();
  }

  void reallocate(size_t newcap){
    T *nbuf = static_cast<T*>(::operator new(sizeof(T)*newcap));
    size_t i=0;
    try {
      for(; i<n; ++i) new (nbuf + i) T(buf[phys(i)]);
    } catch(...) {
      for(size_t j=0;j<i;++j) nbuf[j].~T();
      ::operator delete(nbuf);
      throw;
    }
    destroy_range(0, n);
    ::operator delete(buf);
    buf = nbuf; cap = newcap; head = 0;
  }

  void ensure_capacity(size_t need){
    if(cap==0){
      size_t nc = next_pow2(need>2?need:2);
      buf = static_cast<T*>(::operator new(sizeof(T)*nc));
      cap = nc; head = 0; return;
    }
    if(need <= cap) return;
    size_t nc = cap; while(nc < need) nc <<= 1; reallocate(nc);
  }

public:
  class const_iterator;
  class iterator {
  public:
    deque<T>* owner = nullptr;
    size_t pos = 0; // logical index in [0..owner->n]

    iterator() = default;
    iterator(deque<T>* o, size_t p): owner(o), pos(p) {}

    iterator operator+(const int &k) const { long long np = (long long)pos + (long long)k; return iterator(owner, (size_t)np); }
    iterator operator-(const int &k) const { long long np = (long long)pos - (long long)k; return iterator(owner, (size_t)np); }

    int operator-(const iterator &rhs) const {
      if(owner != rhs.owner) throw invalid_iterator();
      return static_cast<int>(pos) - static_cast<int>(rhs.pos);
    }
    iterator &operator+=(const int &k) { pos = (size_t)((long long)pos + (long long)k); return *this; }
    iterator &operator-=(const int &k) { pos = (size_t)((long long)pos - (long long)k); return *this; }

    iterator operator++(int){ iterator tmp=*this; ++(*this); return tmp; }
    iterator &operator++(){ ++pos; return *this; }
    iterator operator--(int){ iterator tmp=*this; --(*this); return tmp; }
    iterator &operator--(){ --pos; return *this; }

    T &operator*() const { return owner->at(pos); }
    T *operator->() const noexcept { return &owner->at(pos); }

    bool operator==(const iterator &rhs) const { return owner==rhs.owner && pos==rhs.pos; }
    bool operator==(const const_iterator &rhs) const;
    bool operator!=(const iterator &rhs) const { return !(*this==rhs); }
    bool operator!=(const const_iterator &rhs) const;
  };

  class const_iterator {
  public:
    const deque<T>* owner = nullptr;
    size_t pos = 0;

    const_iterator() = default;
    const_iterator(const deque<T>* o, size_t p): owner(o), pos(p) {}
    const_iterator(const iterator &it): owner(it.owner), pos(it.pos) {}

    const_iterator operator+(const int &k) const { long long np=(long long)pos+(long long)k; return const_iterator(owner, (size_t)np); }
    const_iterator operator-(const int &k) const { long long np=(long long)pos-(long long)k; return const_iterator(owner, (size_t)np); }

    int operator-(const const_iterator &rhs) const {
      if(owner != rhs.owner) throw invalid_iterator();
      return static_cast<int>(pos) - static_cast<int>(rhs.pos);
    }
    const_iterator &operator+=(const int &k) { pos = (size_t)((long long)pos + (long long)k); return *this; }
    const_iterator &operator-=(const int &k) { pos = (size_t)((long long)pos - (long long)k); return *this; }

    const_iterator operator++(int){ const_iterator tmp=*this; ++(*this); return tmp; }
    const_iterator &operator++(){ ++pos; return *this; }
    const_iterator operator--(int){ const_iterator tmp=*this; --(*this); return tmp; }
    const_iterator &operator--(){ --pos; return *this; }

    const T &operator*() const { return owner->at(pos); }
    const T *operator->() const noexcept { return &owner->at(pos); }

    bool operator==(const const_iterator &rhs) const { return owner==rhs.owner && pos==rhs.pos; }
    bool operator==(const iterator &rhs) const { return owner==rhs.owner && pos==rhs.pos; }
    bool operator!=(const const_iterator &rhs) const { return !(*this==rhs); }
    bool operator!=(const iterator &rhs) const { return !(*this==rhs); }
  };

  // iterator <-> const_iterator comparisons
  inline bool iterator::operator==(const const_iterator &rhs) const { return owner==rhs.owner && pos==rhs.pos; }
  inline bool iterator::operator!=(const const_iterator &rhs) const { return !(*this==rhs); }

  // constructors
  deque() = default;
  deque(const deque &other): buf(nullptr), cap(0), n(0), head(0) {
    if(other.n==0) return;
    cap = next_pow2(other.n>2?other.n:2);
    buf = static_cast<T*>(::operator new(sizeof(T)*cap));
    head = 0; n = other.n;
    size_t i=0; try{ for(;i<n;++i) new (buf+i) T(other.at(i)); }
    catch(...){ for(size_t j=0;j<i;++j) (buf+j)->~T(); ::operator delete(buf); buf=nullptr; cap=0; n=0; head=0; throw; }
  }

  ~deque(){ clear(); ::operator delete(buf); buf=nullptr; cap=0; }

  deque &operator=(const deque &other){ if(this==&other) return *this; deque tmp(other); swap(tmp); return *this; }
  void swap(deque &o){ std::swap(buf,o.buf); std::swap(cap,o.cap); std::swap(n,o.n); std::swap(head,o.head); }

  // element access
  T &at(const size_t &posi){ if(posi>=n) throw index_out_of_bound(); return buf[phys(posi)]; }
  const T &at(const size_t &posi) const { if(posi>=n) throw index_out_of_bound(); return buf[phys(posi)]; }
  T &operator[](const size_t &posi){ if(posi>=n) throw index_out_of_bound(); return buf[phys(posi)]; }
  const T &operator[](const size_t &posi) const { if(posi>=n) throw index_out_of_bound(); return buf[phys(posi)]; }

  const T &front() const { if(n==0) throw container_is_empty(); return buf[phys(0)]; }
  const T &back() const { if(n==0) throw container_is_empty(); return buf[phys(n-1)]; }

  // iterators
  iterator begin(){ return iterator(this, 0); }
  const_iterator cbegin() const { return const_iterator(this, 0); }

  iterator end(){ return iterator(this, n); }
  const_iterator cend() const { return const_iterator(this, n); }

  // capacity
  bool empty() const { return n==0; }
  size_t size() const { return n; }

  // modifiers
  void clear(){ if(n){ destroy_range(0, n); } n=0; head=0; }

  iterator insert(iterator posi, const T &value){
    if(posi.owner != this) throw invalid_iterator();
    size_t idx = posi.pos; if(idx>n) throw invalid_iterator();
    ensure_capacity(n+1);
    if(idx < n/2){
      // shift left side toward head by one: first create space at front
      head = (head + cap - 1) % cap;
      // move [0..idx-1] right by 1 (from old positions)
      for(size_t i=0; i<idx; ++i){
        size_t dst = phys(i);
        size_t src = phys(i+1);
        if(i==0) new (buf+dst) T(buf[src]); else buf[dst] = buf[src];
      }
      // place value at idx
      if(idx==0) new (buf+phys(idx)) T(value); else buf[phys(idx)] = value;
    } else {
      // shift right side toward tail by one
      for(size_t i=n; i>idx; --i){
        size_t dst = phys(i);
        size_t src = phys(i-1);
        if(i==n) new (buf+dst) T(buf[src]); else buf[dst] = buf[src];
      }
      if(idx==n) new (buf+phys(idx)) T(value); else buf[phys(idx)] = value;
    }
    ++n;
    return iterator(this, idx);
  }

  iterator erase(iterator posi){
    if(n==0) throw container_is_empty();
    if(posi.owner != this) throw invalid_iterator();
    size_t idx = posi.pos; if(idx>=n) throw invalid_iterator();
    if(idx < n/2){
      // shift left part right by 1
      for(size_t i=idx; i>0; --i){
        size_t dst = phys(i);
        size_t src = phys(i-1);
        buf[dst] = buf[src];
      }
      // destroy front element and advance head
      buf[phys(0)].~T();
      head = (head + 1) % cap;
      --n;
      return iterator(this, idx==0? 0 : idx-1);
    } else {
      // shift right part left by 1
      for(size_t i=idx; i+1<n; ++i){
        size_t dst = phys(i);
        size_t src = phys(i+1);
        buf[dst] = buf[src];
      }
      buf[phys(n-1)].~T();
      --n;
      return iterator(this, idx==n? n : idx);
    }
  }

  void push_back(const T &value){ ensure_capacity(n+1); new (buf+phys(n)) T(value); ++n; }
  void pop_back(){ if(n==0) throw container_is_empty(); buf[phys(n-1)].~T(); --n; }

  void push_front(const T &value){ ensure_capacity(n+1); head = (head + cap - 1) % cap; new (buf+phys(0)) T(value); ++n; }
  void pop_front(){ if(n==0) throw container_is_empty(); buf[phys(0)].~T(); head = (head + 1) % cap; --n; }
};

} // namespace sjtu

#endif
