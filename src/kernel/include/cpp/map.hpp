#ifndef PIRU_MAP_HPP
#define PIRU_MAP_HPP

#include <cstddef>
#include <cstdint>
#include <cpp/math.hpp>
#include "list.hpp"
#include <utility>
#include "hash.hpp"
#include "optional.hpp"

namespace piru {
    template<typename K, typename V>
    class map {
    public:
        explicit map(size_t capacity = 16) : _entries(capacity), _capacity(capacity) { _entries.Resize(capacity); }
        ~map() = default;

        void Insert(K&& key, V&& value) {
            if (_size >= _capacity / 2) { // Load factor of 0.5
                Resize();
            }

            size_t hash = hash_provider<K>().Hash(key);
            size_t index = hash % _capacity;

            while (_entries[index].occupied && !_entries[index].deleted) {
                if (_entries[index].key == key) {
                    _entries[index].value = value; // Update existing key
                    return;
                }
                index = (index + 1) % _capacity;
            }

            _entries[index] = {key, value, true, false};
            _size++;
        }

        optional<V> Get(const K& key) const {
            size_t hash = hash_provider<K>().Hash(key);
            size_t index = hash % _capacity;

            while (_entries[index].occupied) {
                if (!_entries[index].deleted && _entries[index].key == key) {
                    return optional<V>(_entries[index].value);
                }
                index = (index + 1) % _capacity;
            }

            return optional<V>();
        }

        void Remove(const K& key) {
            size_t hash = hash_provider<K>().Hash(key);
            size_t index = hash % _capacity;

            while (_entries[index].occupied) {
                if (!_entries[index].deleted && _entries[index].key == key) {
                    _entries[index].deleted = true;

                    // Run the destructors
                    _entries[index].key.~K();
                    _entries[index].value.~V();

                    _size--;
                    return;
                }
                index = (index + 1) % _capacity;
            }
        }

        [[nodiscard]] size_t Size() const {
            return _size;
        }

        [[nodiscard]] size_t Capacity() const {
            return _capacity;
        }

        optional<V> operator[](const K& key) const {
            return Get(key);
        }

    private:
        struct Entry {
            K key;
            V value;
            bool occupied = false;
            bool deleted = false;
        };

        list<Entry> _entries;
        size_t _size = 0;
        size_t _capacity = 16;

        void Resize() {
            _capacity *= 2;
            list<Entry> newEntries(_capacity);

            for (auto& entry : _entries) {
                if (entry.occupied && !entry.deleted) {
                    // Rehash the entry into the new list
                    size_t hash = hash_provider<K>().Hash(entry.key);
                    size_t index = hash % _capacity;

                    while (newEntries[index].occupied) {
                        index = (index + 1) % _capacity; // Linear probing
                    }

                    newEntries[index] = {std::move(entry.key), std::move(entry.value), true, false};
                }
            }

            _entries = std::move(newEntries);
        }

    };
}

#endif //PIRU_MAP_HPP
