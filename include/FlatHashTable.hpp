#pragma once

#include <functional>
#include <cstdint>
#include <type_traits>

using namespace std;

template<typename K, typename V>
class FlatHashTable {
  static_assert(is_pointer_v<V>, "FlatHashTable is intended to store pointer values.");

public:
  explicit FlatHashTable(size_t initial_capacity = 1024);
  ~FlatHashTable();

  FlatHashTable(const FlatHashTable&) = delete;
  FlatHashTable& operator=(const FlatHashTable&) = delete;

  void insert(const K& key, V value);
  bool erase(const K& key);
  V find(const K& key) const;
  void clear();
  void delete_all_values();

private:
  enum class State : uint8_t {EMPTY, OCCUPIED, DELETED};

  struct Entry {
    K key{};
    V value = nullptr;
    State state = State::EMPTY;
  };

  Entry* table_;

  size_t capacity_;
  size_t size_;
  size_t deleted_;

  static constexpr double MAX_LOAD = 0.70;

  size_t index(const K& key) const;

  // Resolves hash collisions using linear probing (open addressing).
  // This contiguous traversal leverages the CPU hardware prefetcher, resulting in
  // near 100% L1 cache hits compared to following scattered pointers in a linked list.
  //
  // Edge Case: When an order is executed or canceled, we cannot mark its index
  // as EMPTY. If we did, a subsequent find() for a key that collided and was
  // placed after this index would falsely terminate. We use State::DELETED as
  // a 'tombstone' to indicate the probe should continue.
  size_t probe(const K& key, bool for_insert) const;

  size_t probe(const K& key, bool for_insert) const;
  void insert_internal(const K& key, V value);
  void rehash(size_t new_capacity);
};

template<typename K, typename V>
FlatHashTable<K, V>::FlatHashTable(size_t initial_capacity) {
  capacity_ = 1;
  while (capacity_ < initial_capacity) {
    capacity_ <<= 1;
  }

  size_ = 0;
  deleted_ = 0;

  table_ = new Entry[capacity_];
}

template<typename K, typename V>
FlatHashTable<K, V>::~FlatHashTable() {
  delete[] table_;
}

template<typename K, typename V>
size_t FlatHashTable<K, V>::index(const K& key) const {
  return std::hash<K>{}(key) & (capacity_ - 1);
}

template<typename K, typename V>
size_t FlatHashTable<K, V>::probe(const K& key, bool for_insert) const {
  size_t idx = index(key);
  size_t first_deleted = capacity_;
  size_t steps = 0;

  while (steps < capacity_) {
    const Entry& entry = table_[idx];

    if (entry.state == State::EMPTY) {
      if (for_insert && first_deleted != capacity_) {
        return first_deleted;
      }
      return idx;
    }

    if (entry.state == State::DELETED) {
      if (for_insert && first_deleted == capacity_) {
        first_deleted = idx;
      }
    }
    else if (entry.state == State::OCCUPIED && entry.key == key) {
      return idx;
    }

    idx = (idx + 1) & (capacity_ - 1);
    steps++;
  }

  return first_deleted != capacity_ ? first_deleted : idx;
}

template<typename K, typename V>
void FlatHashTable<K, V>::insert_internal(const K& key, V value) {
  size_t idx = probe(key, true);

  if (table_[idx].state == State::OCCUPIED) {
    table_[idx].value = value;
    return;
  }

  if (table_[idx].state == State::DELETED) {
    deleted_--;
  }

  table_[idx].key = key;
  table_[idx].value = value;
  table_[idx].state = State::OCCUPIED;

  size_++;
}

template<typename K, typename V>
void FlatHashTable<K, V>::rehash(size_t new_capacity) {
  Entry* old_table = table_;
  size_t old_capacity = capacity_;

  capacity_ = new_capacity;
  size_ = 0;
  deleted_ = 0;

  table_ = new Entry[capacity_];

  for (size_t i = 0; i < old_capacity; i++) {
    if (old_table[i].state == State::OCCUPIED) {
      insert_internal(old_table[i].key, old_table[i].value);
    }
  }

  delete[] old_table;
}

template<typename K, typename V>
void FlatHashTable<K, V>::insert(const K& key, V value) {
  if (size_ + deleted_ >= static_cast<size_t>(capacity_ * MAX_LOAD)) {
    rehash(capacity_ << 1);
  }

  insert_internal(key, value);
}

template<typename K, typename V>
V FlatHashTable<K, V>::find(const K& key) const {
  size_t idx = index(key);
  size_t steps = 0;

  while (steps < capacity_) {
    const Entry& entry = table_[idx];

    if (entry.state == State::EMPTY) {
      return nullptr;
    }

    if (entry.state == State::OCCUPIED && entry.key == key) {
      return entry.value;
    }

    idx = (idx + 1) & (capacity_ - 1);
    steps++;
  }

  return nullptr;
}

template<typename K, typename V>
bool FlatHashTable<K, V>::erase(const K& key) {
  size_t idx = index(key);
  size_t steps = 0;

  while (steps < capacity_) {
    Entry& entry = table_[idx];

    if (entry.state == State::EMPTY) {
      return false;
    }

    if (entry.state == State::OCCUPIED && entry.key == key) {
      entry.state = State::DELETED;
      entry.value = nullptr;

      size_--;
      deleted_++;

      return true;
    }

    idx = (idx + 1) & (capacity_ - 1);
    steps++;
  }

  return false;
}

template<typename K, typename V>
void FlatHashTable<K, V>::clear() {
  delete[] table_;

  table_ = new Entry[capacity_];

  size_ = 0;
  deleted_ = 0;
}

template<typename K, typename V>
void FlatHashTable<K, V>::delete_all_values() {
  for (size_t i = 0; i < capacity_; i++) {
    if (table_[i].state == State::OCCUPIED) {
      delete table_[i].value;
      table_[i].value = nullptr;
    }
  }
}
