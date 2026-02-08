#pragma once
#include <string>
#include <cstdint>
#include <functional>

class HashFuncGen {
public:
    // FNV-1a + finalizer hash function for strings → uint32_t
    // seed позволяет генерировать разные хеш-функции
    explicit HashFuncGen(uint32_t seed = 0) : seed_(seed) {}

    uint32_t operator()(const std::string& key) const {
        return hash_fnv1a(key.data(), key.size(), seed_);
    }

    static uint32_t hash(const std::string& key, uint32_t seed = 0) {
        return hash_fnv1a(key.data(), key.size(), seed);
    }

private:
    uint32_t seed_;

    static uint32_t hash_fnv1a(const char* key, size_t len, uint32_t seed) {
        // FNV-1a base
        uint32_t h = 2166136261u ^ seed;
        for (size_t i = 0; i < len; ++i) {
            h ^= static_cast<uint8_t>(key[i]);
            h *= 16777619u;
        }
        // Finalizer (murmurhash3-style fmix) for better avalanche
        h ^= h >> 16;
        h *= 0x85ebca6b;
        h ^= h >> 13;
        h *= 0xc2b2ae35;
        h ^= h >> 16;
        return h;
    }
};
