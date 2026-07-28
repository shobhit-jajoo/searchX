#pragma once

#include <list>
#include <unordered_map>
#include <optional>

// Fixed-capacity LRU (Least Recently Used) cache.
// get() and put() are both O(1) average, via a hash map pointing into
// a doubly linked list that tracks recency order (front = most recent).
template <typename Key, typename Value>
class LRUCache {
public:
    explicit LRUCache(size_t capacity) : capacity_(capacity) {}

    // Returns the cached value for `key`, or std::nullopt on a miss.
    // A hit moves the entry to the front (most recently used).
    std::optional<Value> get(const Key& key) {
        auto it = index_.find(key);
        if (it == index_.end()) return std::nullopt;

        items_.splice(items_.begin(), items_, it->second);
        return it->second->second;
    }

    // Inserts or updates `key`. Evicts the least recently used entry
    // if the cache is over capacity.
    void put(const Key& key, const Value& value) {
        auto it = index_.find(key);
        if (it != index_.end()) {
            it->second->second = value;
            items_.splice(items_.begin(), items_, it->second);
            return;
        }

        items_.emplace_front(key, value);
        index_[key] = items_.begin();

        if (items_.size() > capacity_) {
            auto last = std::prev(items_.end());
            index_.erase(last->first);
            items_.pop_back();
        }
    }

    size_t size() const { return items_.size(); }

private:
    size_t capacity_;
    std::list<std::pair<Key, Value>> items_; // front = most recently used
    std::unordered_map<Key, typename std::list<std::pair<Key, Value>>::iterator> index_;
};
