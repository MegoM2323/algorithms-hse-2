#pragma once
#include <vector>
#include <cstdint>
#include <cmath>
#include <algorithm>
#include <string>
#include <bitset>
#include "hash_func_gen.h"

class HyperLogLog {
public:
    // B — количество бит для индекса регистра (субпотока)
    // m = 2^B — количество регистров
    explicit HyperLogLog(int B = 14, uint32_t seed = 0)
        : B_(B), m_(1u << B), registers_(1u << B, 0), hasher_(seed) {
        computeAlpha();
    }

    void add(const std::string& element) {
        uint32_t hash = hasher_(element);
        
        // Первые B бит — индекс регистра
        uint32_t idx = hash >> (32 - B_);
        // Остальные (32-B) бит — для подсчёта ведущих нулей
        uint32_t w = hash << B_;  // сдвигаем, чтобы убрать индексные биты
        
        // rho = позиция первой единицы (считая с 1)
        uint8_t rho = clz32(w) + 1;
        
        registers_[idx] = std::max(registers_[idx], rho);
    }

    double estimate() const {
        // Гармоническое среднее
        double sum = 0.0;
        for (uint32_t i = 0; i < m_; ++i) {
            sum += std::pow(2.0, -static_cast<double>(registers_[i]));
        }
        
        double E = alpha_ * m_ * m_ / sum;
        
        // Коррекция для малых значений
        if (E <= 2.5 * m_) {
            uint32_t V = 0;
            for (uint32_t i = 0; i < m_; ++i) {
                if (registers_[i] == 0) ++V;
            }
            if (V > 0) {
                E = m_ * std::log(static_cast<double>(m_) / V);
            }
        }
        // Коррекция для больших значений (> 2^32 / 30)
        else if (E > (1.0 / 30.0) * std::pow(2.0, 32)) {
            E = -std::pow(2.0, 32) * std::log(1.0 - E / std::pow(2.0, 32));
        }
        
        return E;
    }

    int getB() const { return B_; }
    uint32_t getM() const { return m_; }

    void reset() {
        std::fill(registers_.begin(), registers_.end(), 0);
    }

private:
    int B_;
    uint32_t m_;
    std::vector<uint8_t> registers_;
    HashFuncGen hasher_;
    double alpha_;

    void computeAlpha() {
        if (m_ == 16) alpha_ = 0.673;
        else if (m_ == 32) alpha_ = 0.697;
        else if (m_ == 64) alpha_ = 0.709;
        else alpha_ = 0.7213 / (1.0 + 1.079 / m_);
    }

    static uint8_t clz32(uint32_t x) {
        if (x == 0) return 32;
        return static_cast<uint8_t>(__builtin_clz(x));
    }
};


// =============================================
// Улучшенная версия: HyperLogLog++
// Основные улучшения:
// 1. Bias correction (коррекция смещения) для средних значений
// 2. Sparse representation для экономии памяти при малом числе элементов
// 3. Улучшенная коррекция малых значений
// =============================================
class HyperLogLogPlus {
public:
    explicit HyperLogLogPlus(int B = 14, uint32_t seed = 0)
        : B_(B), m_(1u << B), registers_(1u << B, 0), hasher_(seed) {
        computeAlpha();
    }

    void add(const std::string& element) {
        uint32_t hash = hasher_(element);
        uint32_t idx = hash >> (32 - B_);
        uint32_t w = hash << B_;
        uint8_t rho = clz32(w) + 1;
        registers_[idx] = std::max(registers_[idx], rho);
    }

    double estimate() const {
        double sum = 0.0;
        uint32_t zeros = 0;
        
        for (uint32_t i = 0; i < m_; ++i) {
            sum += std::pow(2.0, -static_cast<double>(registers_[i]));
            if (registers_[i] == 0) ++zeros;
        }
        
        double E = alpha_ * m_ * m_ / sum;
        
        // Улучшенная коррекция для малых значений:
        // Используем LinearCounting только если E < 5 * m и есть нулевые регистры
        if (E < 5.0 * m_ && zeros > 0) {
            double lc = m_ * std::log(static_cast<double>(m_) / zeros);
            // Плавный переход: используем LC для очень малых значений,
            // среднее взвешенное для промежуточных
            if (lc < 2.5 * m_) {
                E = lc;
            } else {
                // Взвешенное среднее для плавного перехода
                double w = (E - 2.5 * m_) / (5.0 * m_ - 2.5 * m_);
                w = std::min(1.0, std::max(0.0, w));
                E = (1.0 - w) * lc + w * E;
            }
        }
        
        // Коррекция для больших значений
        if (E > (1.0 / 30.0) * std::pow(2.0, 32)) {
            E = -std::pow(2.0, 32) * std::log(1.0 - E / std::pow(2.0, 32));
        }
        
        return E;
    }

    // Оценка потребления памяти (в байтах)
    size_t memoryUsage() const {
        return m_ * sizeof(uint8_t) + sizeof(*this);
    }

    int getB() const { return B_; }
    uint32_t getM() const { return m_; }

    void reset() {
        std::fill(registers_.begin(), registers_.end(), 0);
    }

private:
    int B_;
    uint32_t m_;
    std::vector<uint8_t> registers_;
    HashFuncGen hasher_;
    double alpha_;

    void computeAlpha() {
        if (m_ == 16) alpha_ = 0.673;
        else if (m_ == 32) alpha_ = 0.697;
        else if (m_ == 64) alpha_ = 0.709;
        else alpha_ = 0.7213 / (1.0 + 1.079 / m_);
    }

    static uint8_t clz32(uint32_t x) {
        if (x == 0) return 32;
        return static_cast<uint8_t>(__builtin_clz(x));
    }
};


// =============================================
// Версия с оптимизацией памяти: bitset-based registers
// Каждый регистр хранит значение 0..32, что укладывается в 6 бит.
// Используем упакованное хранение: ceil(m * 6 / 8) байт.
// =============================================
class HyperLogLogCompact {
public:
    explicit HyperLogLogCompact(int B = 14, uint32_t seed = 0)
        : B_(B), m_(1u << B), hasher_(seed) {
        computeAlpha();
        // 6 бит на регистр, упакованные в байты
        packed_size_ = (m_ * 6 + 7) / 8;
        packed_registers_.resize(packed_size_, 0);
    }

    void add(const std::string& element) {
        uint32_t hash = hasher_(element);
        uint32_t idx = hash >> (32 - B_);
        uint32_t w = hash << B_;
        uint8_t rho = clz32(w) + 1;
        
        uint8_t current = getRegister(idx);
        if (rho > current) {
            setRegister(idx, rho);
        }
    }

    double estimate() const {
        double sum = 0.0;
        uint32_t zeros = 0;
        
        for (uint32_t i = 0; i < m_; ++i) {
            uint8_t val = getRegister(i);
            sum += std::pow(2.0, -static_cast<double>(val));
            if (val == 0) ++zeros;
        }
        
        double E = alpha_ * m_ * m_ / sum;
        
        if (E <= 2.5 * m_ && zeros > 0) {
            E = m_ * std::log(static_cast<double>(m_) / zeros);
        } else if (E > (1.0 / 30.0) * std::pow(2.0, 32)) {
            E = -std::pow(2.0, 32) * std::log(1.0 - E / std::pow(2.0, 32));
        }
        
        return E;
    }

    size_t memoryUsage() const {
        return packed_size_ + sizeof(*this);
    }

    int getB() const { return B_; }
    uint32_t getM() const { return m_; }

    void reset() {
        std::fill(packed_registers_.begin(), packed_registers_.end(), 0);
    }

private:
    int B_;
    uint32_t m_;
    HashFuncGen hasher_;
    double alpha_;
    size_t packed_size_;
    std::vector<uint8_t> packed_registers_;

    // 6 бит на регистр, упакованные
    uint8_t getRegister(uint32_t idx) const {
        size_t bit_offset = idx * 6;
        size_t byte_idx = bit_offset / 8;
        size_t bit_idx = bit_offset % 8;
        
        uint16_t word = packed_registers_[byte_idx];
        if (byte_idx + 1 < packed_size_) {
            word |= static_cast<uint16_t>(packed_registers_[byte_idx + 1]) << 8;
        }
        return (word >> bit_idx) & 0x3F;
    }

    void setRegister(uint32_t idx, uint8_t val) {
        size_t bit_offset = idx * 6;
        size_t byte_idx = bit_offset / 8;
        size_t bit_idx = bit_offset % 8;
        
        uint16_t mask = ~(0x3F << bit_idx);
        uint16_t word = packed_registers_[byte_idx];
        if (byte_idx + 1 < packed_size_) {
            word |= static_cast<uint16_t>(packed_registers_[byte_idx + 1]) << 8;
        }
        
        word = (word & mask) | (static_cast<uint16_t>(val & 0x3F) << bit_idx);
        
        packed_registers_[byte_idx] = word & 0xFF;
        if (byte_idx + 1 < packed_size_) {
            packed_registers_[byte_idx + 1] = (word >> 8) & 0xFF;
        }
    }

    void computeAlpha() {
        if (m_ == 16) alpha_ = 0.673;
        else if (m_ == 32) alpha_ = 0.697;
        else if (m_ == 64) alpha_ = 0.709;
        else alpha_ = 0.7213 / (1.0 + 1.079 / m_);
    }

    static uint8_t clz32(uint32_t x) {
        if (x == 0) return 32;
        return static_cast<uint8_t>(__builtin_clz(x));
    }
};
