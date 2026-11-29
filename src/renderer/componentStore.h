#pragma once

#include <unordered_map>
#include <glm/glm.hpp>

template <class T, class Key = int>
class ComponentStore {
public:
    T& add(const Key& e, T value = {}) { return data[e] = std::move(value); }
    void remove(const Key& e) { data.erase(e); }
    bool has(const Key& e) const { return data.contains(e); }
    T* get(const Key& e) { auto it = data.find(e); return it == data.end() ? nullptr : &it->second; }
    const T* get(const Key& e) const { auto it = data.find(e); return it == data.end() ? nullptr : &it->second; }

    auto find(const T& value) { return std::ranges::find_if(data, [&](const auto& kv) { return kv.second == value; }); }
    auto find(const T& value) const { return std::ranges::find_if(data, [&](const auto& kv) { return kv.second == value; }); }

    bool contains(const T& value) const { return find(value) != data.end(); }

    template <class F>
    void each(F fn) { for (auto& [e, c] : data) fn(e, c); }

    auto begin()       { return data.begin(); }
    auto end()         { return data.end(); }
    auto begin() const { return data.begin(); }
    auto end()   const { return data.end(); }

private:
    std::unordered_map<Key, T> data;
};