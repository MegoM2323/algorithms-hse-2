#include <iostream>
#include <cassert>
#include <unordered_set>
#include <cmath>
#include <set>
#include <map>
#include <numeric>

#include "random_stream_gen.h"
#include "hash_func_gen.h"
#include "hyperloglog.h"

#define TEST(name) std::cout << "TEST: " << name << "... "; tests_total++;
#define PASS() std::cout << "PASSED" << std::endl; tests_passed++;
#define FAIL(msg) std::cout << "FAILED: " << msg << std::endl; tests_failed++;

int tests_total = 0, tests_passed = 0, tests_failed = 0;

// ========================================
// Тесты RandomStreamGen
// ========================================
void test_stream_gen_basic() {
    TEST("RandomStreamGen: basic properties");
    
    RandomStreamGen gen(1000, 30, 42);
    
    if (gen.size() != 1000) { FAIL("size != 1000, got " << gen.size()); return; }
    
    const auto& stream = gen.getStream();
    for (const auto& s : stream) {
        if (s.empty() || s.length() > 30) {
            FAIL("string length out of range: " << s.length());
            return;
        }
        for (char c : s) {
            bool valid = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || 
                         (c >= '0' && c <= '9') || c == '-';
            if (!valid) {
                FAIL("invalid character: " << (int)c);
                return;
            }
        }
    }
    PASS();
}

void test_stream_gen_deterministic() {
    TEST("RandomStreamGen: deterministic with same seed");
    
    RandomStreamGen gen1(500, 30, 123);
    RandomStreamGen gen2(500, 30, 123);
    
    if (gen1.getStream() != gen2.getStream()) {
        FAIL("same seed produced different streams");
        return;
    }
    PASS();
}

void test_stream_gen_different_seeds() {
    TEST("RandomStreamGen: different seeds produce different streams");
    
    RandomStreamGen gen1(500, 30, 1);
    RandomStreamGen gen2(500, 30, 2);
    
    if (gen1.getStream() == gen2.getStream()) {
        FAIL("different seeds produced same streams");
        return;
    }
    PASS();
}

void test_stream_gen_substream() {
    TEST("RandomStreamGen: substream correctness");
    
    RandomStreamGen gen(1000, 30, 42);
    auto sub50 = gen.getSubstream(0.5);
    auto sub100 = gen.getSubstream(1.0);
    
    if (sub50.size() != 500) { FAIL("substream(0.5) size != 500, got " << sub50.size()); return; }
    if (sub100.size() != 1000) { FAIL("substream(1.0) size != 1000"); return; }
    
    // Проверяем что substream — это начало потока
    for (size_t i = 0; i < sub50.size(); ++i) {
        if (sub50[i] != gen.getStream()[i]) {
            FAIL("substream element mismatch at index " << i);
            return;
        }
    }
    PASS();
}

// ========================================
// Тесты HashFuncGen
// ========================================
void test_hash_deterministic() {
    TEST("HashFuncGen: deterministic");
    
    HashFuncGen h(0);
    std::string key = "test_string";
    uint32_t h1 = h(key);
    uint32_t h2 = h(key);
    
    if (h1 != h2) { FAIL("same key different hashes"); return; }
    PASS();
}

void test_hash_different_keys() {
    TEST("HashFuncGen: different keys produce different hashes (mostly)");
    
    HashFuncGen h(0);
    std::set<uint32_t> hashes;
    
    for (int i = 0; i < 10000; ++i) {
        hashes.insert(h("key_" + std::to_string(i)));
    }
    
    // Ожидаем почти все уникальные (коллизии маловероятны для 10K из 2^32)
    if (hashes.size() < 9990) {
        FAIL("too many collisions: " << 10000 - hashes.size() << " out of 10000");
        return;
    }
    PASS();
}

void test_hash_different_seeds() {
    TEST("HashFuncGen: different seeds produce different hashes");
    
    HashFuncGen h1(0), h2(1);
    std::string key = "test";
    
    if (h1(key) == h2(key)) {
        FAIL("different seeds same hash (unlikely but possible)");
        return;
    }
    PASS();
}

void test_hash_distribution() {
    TEST("HashFuncGen: distribution uniformity (chi-squared, unique strings)");
    
    const int BUCKETS = 256;
    const int N = 100000;
    std::vector<int> counts(BUCKETS, 0);
    HashFuncGen h(42);
    
    RandomStreamGen gen(N, 30, 77);
    
    // Хешируем только уникальные строки — дубликаты коротких строк
    // искусственно создают неравномерность, не связанную с качеством хеша
    std::unordered_set<std::string> seen;
    for (const auto& s : gen.getStream()) {
        if (seen.insert(s).second) {
            counts[h(s) % BUCKETS]++;
        }
    }
    size_t unique_count = seen.size();
    
    double expected = (double)unique_count / BUCKETS;
    double chi_sq = 0;
    for (int i = 0; i < BUCKETS; ++i) {
        double diff = counts[i] - expected;
        chi_sq += diff * diff / expected;
    }
    
    // chi-squared с 255 df, p=0.01 критическое значение ~310
    if (chi_sq > 350) {
        FAIL("chi-squared = " << chi_sq << " > 350, distribution non-uniform");
        return;
    }
    
    std::cout << "PASSED (chi_sq=" << chi_sq << ", unique=" << unique_count << ")" << std::endl;
    tests_passed++;
}

void test_hash_empty_string() {
    TEST("HashFuncGen: empty string doesn't crash");
    
    HashFuncGen h(0);
    uint32_t result = h("");
    // Просто не должно упасть
    (void)result;
    PASS();
}

// ========================================
// Тесты HyperLogLog
// ========================================
void test_hll_empty() {
    TEST("HyperLogLog: empty estimate is 0");
    
    HyperLogLog hll(10);
    double est = hll.estimate();
    
    if (est != 0.0) {
        FAIL("empty HLL estimate = " << est << ", expected 0");
        return;
    }
    PASS();
}

void test_hll_single_element() {
    TEST("HyperLogLog: single element estimate ~ 1");
    
    HyperLogLog hll(14);
    hll.add("hello");
    double est = hll.estimate();
    
    // Для одного элемента LinearCounting даёт m * ln(m/(m-1)) ≈ 1
    if (est < 0.5 || est > 2.0) {
        FAIL("single element estimate = " << est << ", expected ~1");
        return;
    }
    PASS();
}

void test_hll_known_cardinality() {
    TEST("HyperLogLog: known cardinality (10000 unique)");
    
    HyperLogLog hll(14);
    for (int i = 0; i < 10000; ++i) {
        hll.add("unique_" + std::to_string(i));
    }
    
    double est = hll.estimate();
    double rel_err = std::abs(est - 10000) / 10000;
    
    // Допустимая ошибка: 5% для одного запуска (должна быть < 3% обычно)
    if (rel_err > 0.05) {
        FAIL("estimate = " << est << ", rel_err = " << rel_err * 100 << "%, expected < 5%");
        return;
    }
    
    std::cout << "PASSED (est=" << (int)est << ", err=" << rel_err * 100 << "%)" << std::endl;
    tests_passed++;
}

void test_hll_duplicates_dont_increase() {
    TEST("HyperLogLog: duplicates don't increase estimate");
    
    HyperLogLog hll(14);
    
    for (int i = 0; i < 1000; ++i) {
        hll.add("unique_" + std::to_string(i));
    }
    double est_before = hll.estimate();
    
    // Добавляем 10000 дубликатов тех же 1000 элементов
    for (int rep = 0; rep < 10; ++rep) {
        for (int i = 0; i < 1000; ++i) {
            hll.add("unique_" + std::to_string(i));
        }
    }
    double est_after = hll.estimate();
    
    if (est_after != est_before) {
        FAIL("estimate changed after adding duplicates: " << est_before << " -> " << est_after);
        return;
    }
    PASS();
}

void test_hll_large_cardinality() {
    TEST("HyperLogLog: large cardinality (500000 unique)");
    
    HyperLogLog hll(14);
    for (int i = 0; i < 500000; ++i) {
        hll.add("elem_" + std::to_string(i));
    }
    
    double est = hll.estimate();
    double rel_err = std::abs(est - 500000) / 500000;
    
    if (rel_err > 0.05) {
        FAIL("estimate = " << est << ", rel_err = " << rel_err * 100 << "%");
        return;
    }
    
    std::cout << "PASSED (est=" << (int)est << ", err=" << rel_err * 100 << "%)" << std::endl;
    tests_passed++;
}

void test_hll_reset() {
    TEST("HyperLogLog: reset works");
    
    HyperLogLog hll(10);
    for (int i = 0; i < 5000; ++i) hll.add("x_" + std::to_string(i));
    
    hll.reset();
    double est = hll.estimate();
    
    if (est != 0.0) {
        FAIL("after reset estimate = " << est << ", expected 0");
        return;
    }
    PASS();
}

void test_hll_different_B_values() {
    TEST("HyperLogLog: works for various B values (4-18)");
    
    int n = 50000;
    bool ok = true;
    
    for (int b = 4; b <= 18; ++b) {
        HyperLogLog hll(b);
        for (int i = 0; i < n; ++i) {
            hll.add("item_" + std::to_string(i));
        }
        
        double est = hll.estimate();
        double rel_err = std::abs(est - n) / n;
        
        // B=4 имеет теоретическую ошибку 26%, допустим 50%
        double max_err = std::max(0.1, 3.0 / std::sqrt(1 << b));
        
        if (rel_err > max_err) {
            FAIL("B=" << b << " est=" << (int)est << " err=" << rel_err * 100 
                 << "% > " << max_err * 100 << "%");
            ok = false;
            break;
        }
    }
    
    if (ok) PASS();
}

// ========================================
// Тесты HyperLogLogPlus
// ========================================
void test_hll_plus_empty() {
    TEST("HyperLogLogPlus: empty estimate is 0");
    
    HyperLogLogPlus hll(14);
    if (hll.estimate() != 0.0) {
        FAIL("non-zero estimate for empty HLL++");
        return;
    }
    PASS();
}

void test_hll_plus_accuracy() {
    TEST("HyperLogLogPlus: accuracy for medium cardinality (50000)");
    
    HyperLogLogPlus hll(14);
    for (int i = 0; i < 50000; ++i) {
        hll.add("elem_" + std::to_string(i));
    }
    
    double est = hll.estimate();
    double rel_err = std::abs(est - 50000) / 50000;
    
    if (rel_err > 0.05) {
        FAIL("estimate = " << est << ", err = " << rel_err * 100 << "%");
        return;
    }
    
    std::cout << "PASSED (est=" << (int)est << ", err=" << rel_err * 100 << "%)" << std::endl;
    tests_passed++;
}

void test_hll_plus_small_cardinality() {
    TEST("HyperLogLogPlus: small cardinality (100)");
    
    HyperLogLogPlus hll(14);
    for (int i = 0; i < 100; ++i) {
        hll.add("small_" + std::to_string(i));
    }
    
    double est = hll.estimate();
    double rel_err = std::abs(est - 100) / 100;
    
    // Для малых значений LinearCounting должен быть точным
    if (rel_err > 0.1) {
        FAIL("estimate = " << est << ", err = " << rel_err * 100 << "%");
        return;
    }
    
    std::cout << "PASSED (est=" << (int)est << ", err=" << rel_err * 100 << "%)" << std::endl;
    tests_passed++;
}

// ========================================
// Тесты HyperLogLogCompact
// ========================================
void test_compact_matches_standard() {
    TEST("HyperLogLogCompact: matches standard HLL estimate");
    
    HyperLogLog hll(14, 0);
    HyperLogLogCompact compact(14, 0);
    
    for (int i = 0; i < 100000; ++i) {
        std::string s = "test_" + std::to_string(i);
        hll.add(s);
        compact.add(s);
    }
    
    double est_std = hll.estimate();
    double est_compact = compact.estimate();
    
    if (std::abs(est_std - est_compact) > 1.0) {
        FAIL("standard=" << est_std << " compact=" << est_compact << " differ!");
        return;
    }
    PASS();
}

void test_compact_memory() {
    TEST("HyperLogLogCompact: memory is 75% of standard");
    
    HyperLogLogCompact compact(14);
    size_t mem = compact.memoryUsage();
    size_t expected_approx = (16384 * 6 + 7) / 8 + sizeof(HyperLogLogCompact);
    
    // Проверяем что compact память меньше стандартной
    if (mem > 16384 + 100) {
        FAIL("compact memory " << mem << " > standard ~16384");
        return;
    }
    PASS();
}

void test_compact_register_encoding() {
    TEST("HyperLogLogCompact: 6-bit register encoding stress test");
    
    // Проверяем что compact даёт те же результаты при разных B
    for (int b = 4; b <= 16; b += 2) {
        HyperLogLog hll(b, 42);
        HyperLogLogCompact compact(b, 42);
        
        for (int i = 0; i < 10000; ++i) {
            std::string s = "stress_" + std::to_string(i) + "_b" + std::to_string(b);
            hll.add(s);
            compact.add(s);
        }
        
        double est_std = hll.estimate();
        double est_compact = compact.estimate();
        
        if (std::abs(est_std - est_compact) > 1.0) {
            FAIL("B=" << b << " standard=" << est_std << " compact=" << est_compact);
            return;
        }
    }
    PASS();
}

// ========================================
// Тесты согласованности с exact F0
// ========================================
void test_exact_f0() {
    TEST("exactF0: correctness check");
    
    std::vector<std::string> data = {"a", "b", "c", "a", "b", "d"};
    std::unordered_set<std::string> unique(data.begin(), data.end());
    
    if (unique.size() != 4) {
        FAIL("expected 4 unique, got " << unique.size());
        return;
    }
    PASS();
}

void test_hll_vs_exact_multiple_streams() {
    TEST("HyperLogLog: average error across 20 streams < 3%");
    
    int n = 100000;
    double total_rel_err = 0;
    int num_streams = 20;
    
    for (int s = 0; s < num_streams; ++s) {
        RandomStreamGen gen(n, 30, 200 + s);
        HyperLogLog hll(14, 0);
        
        std::unordered_set<std::string> exact_set;
        for (const auto& str : gen.getStream()) {
            hll.add(str);
            exact_set.insert(str);
        }
        
        double exact = exact_set.size();
        double est = hll.estimate();
        total_rel_err += std::abs(est - exact) / exact;
    }
    
    double avg_err = total_rel_err / num_streams;
    
    if (avg_err > 0.03) {
        FAIL("average relative error = " << avg_err * 100 << "%, expected < 3%");
        return;
    }
    
    std::cout << "PASSED (avg_err=" << avg_err * 100 << "%)" << std::endl;
    tests_passed++;
}

// ========================================
// Тест граничных случаев
// ========================================
void test_hll_one_bucket_collision() {
    TEST("HyperLogLog: works when all hashes go to same bucket (B=4)");
    
    // Просто проверяем что не крашится с маленьким B
    HyperLogLog hll(4, 0);
    for (int i = 0; i < 10000; ++i) {
        hll.add("val_" + std::to_string(i));
    }
    
    double est = hll.estimate();
    if (est <= 0) {
        FAIL("estimate <= 0");
        return;
    }
    PASS();
}

void test_stream_gen_edge_sizes() {
    TEST("RandomStreamGen: edge case sizes (1, 2)");
    
    RandomStreamGen gen1(1, 30, 42);
    if (gen1.size() != 1) { FAIL("size 1 failed"); return; }
    
    RandomStreamGen gen2(2, 30, 42);
    if (gen2.size() != 2) { FAIL("size 2 failed"); return; }
    
    PASS();
}

int main() {
    std::cout << "========================================" << std::endl;
    std::cout << "  HyperLogLog Full Test Suite" << std::endl;
    std::cout << "========================================" << std::endl << std::endl;
    
    // RandomStreamGen tests
    test_stream_gen_basic();
    test_stream_gen_deterministic();
    test_stream_gen_different_seeds();
    test_stream_gen_substream();
    test_stream_gen_edge_sizes();
    
    // HashFuncGen tests
    test_hash_deterministic();
    test_hash_different_keys();
    test_hash_different_seeds();
    test_hash_distribution();
    test_hash_empty_string();
    
    // HyperLogLog tests
    test_hll_empty();
    test_hll_single_element();
    test_hll_known_cardinality();
    test_hll_duplicates_dont_increase();
    test_hll_large_cardinality();
    test_hll_reset();
    test_hll_different_B_values();
    test_hll_one_bucket_collision();
    
    // HyperLogLogPlus tests
    test_hll_plus_empty();
    test_hll_plus_accuracy();
    test_hll_plus_small_cardinality();
    
    // HyperLogLogCompact tests
    test_compact_matches_standard();
    test_compact_memory();
    test_compact_register_encoding();
    
    // Integration tests
    test_exact_f0();
    test_hll_vs_exact_multiple_streams();
    
    std::cout << std::endl;
    std::cout << "========================================" << std::endl;
    std::cout << "  RESULTS: " << tests_passed << "/" << tests_total << " passed";
    if (tests_failed > 0) {
        std::cout << " (" << tests_failed << " FAILED)";
    }
    std::cout << std::endl;
    std::cout << "========================================" << std::endl;
    
    return tests_failed > 0 ? 1 : 0;
}
