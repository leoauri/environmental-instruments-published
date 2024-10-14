// Circular buffer implementation adapted from https://github.com/acids-ircam/nn_tilde

#pragma once
#include <memory>
#include <algorithm>

template <class T> class circular_buffer {
public:
  circular_buffer();
  void initialize(size_t size);
  bool empty();
  bool full();
  void put(const T *input_array, int N);
  void put(const T& value);
  void put_repeat(const T& value, int N);
  void get(T *output_array, int N);
  void reset();
  size_t size();
  void shave(const size_t new_size);

  bool freezing = false;

protected:
  std::unique_ptr<T[]> _buffer;
  size_t _max_size;

  unsigned int _head = 0;
  unsigned int _tail = 0;
  bool _full = false;
};

template <class T>
circular_buffer<T>::circular_buffer() {}

template <class T>
void circular_buffer<T>::initialize(size_t size) {
  _buffer = std::make_unique<T[]>(size);
  // last element of _buffer might be accessed if freezing is on
  _buffer[size - 1] = T();
  _max_size = size;
}

template <class T>
bool circular_buffer<T>::empty() {
  return (!_full && _head == _tail);
}

template <class T>
bool circular_buffer<T>::full() {
  return _full;
}

template <class T>
void circular_buffer<T>::put(const T *input_array, int N) {
  if (!_max_size)
    return;

  while (N--) {
    _buffer[_head] = *(input_array++);
    _head = (_head + 1) % _max_size;
    if (_full)
      _tail = (_tail + 1) % _max_size;
    _full = _head == _tail;
  }
}

template <class T>
inline void circular_buffer<T>::put(const T &value)
{
  if (!_max_size)
    return;

  _buffer[_head] = value;
  _head = (_head + 1) % _max_size;
  if (_full)
    _tail = (_tail + 1) % _max_size;
  _full = _head == _tail;
}

template <class T>
void circular_buffer<T>::put_repeat(const T& value, int N) {
  if (!_max_size)
    return;

  while (N--) {
    _buffer[_head] = value;  // Assign the same value repeatedly
    _head = (_head + 1) % _max_size;
    if (_full)
      _tail = (_tail + 1) % _max_size;
    _full = _head == _tail;
  }
}

template <class T>
void circular_buffer<T>::get(T *output_array, int N) {
  if (!_max_size)
    return;

  while (N--) {
    if (empty()) {
      if (freezing)
      {
        size_t lastTail = (_tail == 0) ? _max_size - 1 : _tail - 1;
        *(output_array++) = _buffer[lastTail];
      }
      else
      {
        *(output_array++) = T();
      }
    } else {
      *(output_array++) = _buffer[_tail];
      _tail = (_tail + 1) % _max_size;
      _full = false;
    }
  }
}

template <class T>
void circular_buffer<T>::reset() {
  _head = _tail;
  _full = false;
}

// Number of elements the currently holds
template <class T>
size_t circular_buffer<T>::size() {
    if (_full) {
        return _max_size;
    } else if (_head >= _tail) {
        return _head - _tail;
    } else {
        return _max_size - _tail + _head;
    }
}

// Retain new_size most recent by discarding stale elements
template <class T>
void circular_buffer<T>::shave(const size_t new_size)
{
  while (size() > new_size) {
    _tail = (_tail + 1) % _max_size;
    _full = false;
  }
}
