#include <iostream>
#include <fstream>
#include <unordered_set>
#include <cmath>
#include <vector>
#include <numeric>
#include <iomanip>

#include "random_stream_gen.h"
#include "hash_func_gen.h"
#include "hyperloglog.h"

// Вычисление точного F0 (количества уникальных элементов)
size_t exactF0(const std::vector<std::string>& stream, size_t count) {
    std::unordered_set<std::string> unique;
    for (size_t i = 0; i < count && i < stream.size(); ++i) {
        unique.insert(stream[i]);
    }
    return unique.size();
}

struct StepResult {
    double fraction;      // доля обработанного потока
    size_t processed;     // количество обработанных элементов
    size_t exactCount;    // точное F0
    double hllEstimate;   // оценка HLL
    double hllPlusEstimate; // оценка HLL++
    double hllCompactEstimate; // оценка HLL compact
};

// Запуск эксперимента для одного потока
std::vector<StepResult> runExperiment(
    const std::vector<std::string>& stream,
    int B, uint32_t seed, int steps = 20
) {
    HyperLogLog hll(B, seed);
    HyperLogLogPlus hllPlus(B, seed);
    HyperLogLogCompact hllCompact(B, seed);
    
    std::vector<StepResult> results;
    size_t n = stream.size();
    
    for (int step = 1; step <= steps; ++step) {
        size_t count = static_cast<size_t>(
            static_cast<double>(step) / steps * n
        );
        if (count == 0) count = 1;
        
        // Добавляем элементы от предыдущего шага до текущего
        size_t prev_count = step > 1 
            ? static_cast<size_t>(static_cast<double>(step - 1) / steps * n) 
            : 0;
        
        for (size_t i = prev_count; i < count; ++i) {
            hll.add(stream[i]);
            hllPlus.add(stream[i]);
            hllCompact.add(stream[i]);
        }
        
        StepResult res;
        res.fraction = static_cast<double>(step) / steps;
        res.processed = count;
        res.exactCount = exactF0(stream, count);
        res.hllEstimate = hll.estimate();
        res.hllPlusEstimate = hllPlus.estimate();
        res.hllCompactEstimate = hllCompact.estimate();
        
        results.push_back(res);
    }
    
    return results;
}

int main() {
    const int B = 14;  // 2^14 = 16384 регистров
    const int NUM_STREAMS = 10;
    const int STEPS = 20;
    
    // Размеры потоков
    std::vector<size_t> stream_sizes = {
        10000, 50000, 100000, 200000, 500000
    };
    
    std::cout << "=== HyperLogLog Experiment ===" << std::endl;
    std::cout << "B = " << B << " (m = " << (1 << B) << " registers)" << std::endl;
    std::cout << "Streams per size: " << NUM_STREAMS << std::endl;
    std::cout << "Steps per stream: " << STEPS << std::endl;
    std::cout << std::endl;
    
    // =============================
    // 1. Данные для Графика №1 (один поток, HLL vs exact)
    // =============================
    {
        std::ofstream csv("data/graph1_data.csv");
        csv << "step,fraction,processed,exact_F0,hll_estimate,hll_plus_estimate,hll_compact_estimate\n";
        
        RandomStreamGen gen(200000, 30, 12345);
        auto results = runExperiment(gen.getStream(), B, 0, STEPS);
        
        for (int i = 0; i < (int)results.size(); ++i) {
            auto& r = results[i];
            csv << (i+1) << "," 
                << r.fraction << "," 
                << r.processed << ","
                << r.exactCount << ","
                << std::fixed << std::setprecision(2)
                << r.hllEstimate << ","
                << r.hllPlusEstimate << ","
                << r.hllCompactEstimate << "\n";
        }
        
        std::cout << "Graph 1 data saved to data/graph1_data.csv" << std::endl;
    }
    
    // =============================
    // 2. Данные для Графика №2 (статистики по нескольким потокам)
    // =============================
    {
        // Для каждого шага собираем оценки со всех потоков
        size_t target_size = 200000;
        
        // Матрица: [step][stream_idx] = estimate
        std::vector<std::vector<double>> hll_estimates(STEPS);
        std::vector<std::vector<double>> hll_plus_estimates(STEPS);
        std::vector<std::vector<size_t>> exact_values(STEPS);
        
        for (int s = 0; s < NUM_STREAMS; ++s) {
            unsigned seed = 100 + s * 37;
            RandomStreamGen gen(target_size, 30, seed);
            auto results = runExperiment(gen.getStream(), B, 0, STEPS);
            
            for (int i = 0; i < STEPS; ++i) {
                hll_estimates[i].push_back(results[i].hllEstimate);
                hll_plus_estimates[i].push_back(results[i].hllPlusEstimate);
                exact_values[i].push_back(results[i].exactCount);
            }
        }
        
        std::ofstream csv("data/graph2_data.csv");
        csv << "step,fraction,mean_exact,mean_hll,std_hll,mean_hll_plus,std_hll_plus\n";
        
        for (int i = 0; i < STEPS; ++i) {
            double fraction = static_cast<double>(i + 1) / STEPS;
            
            // Среднее exact
            double mean_exact = 0;
            for (auto v : exact_values[i]) mean_exact += v;
            mean_exact /= exact_values[i].size();
            
            // Среднее и стд HLL
            double mean_hll = 0;
            for (auto v : hll_estimates[i]) mean_hll += v;
            mean_hll /= hll_estimates[i].size();
            
            double var_hll = 0;
            for (auto v : hll_estimates[i]) var_hll += (v - mean_hll) * (v - mean_hll);
            var_hll /= hll_estimates[i].size();
            double std_hll = std::sqrt(var_hll);
            
            // Среднее и стд HLL++
            double mean_hll_plus = 0;
            for (auto v : hll_plus_estimates[i]) mean_hll_plus += v;
            mean_hll_plus /= hll_plus_estimates[i].size();
            
            double var_hll_plus = 0;
            for (auto v : hll_plus_estimates[i]) {
                var_hll_plus += (v - mean_hll_plus) * (v - mean_hll_plus);
            }
            var_hll_plus /= hll_plus_estimates[i].size();
            double std_hll_plus = std::sqrt(var_hll_plus);
            
            csv << (i+1) << ","
                << std::fixed << std::setprecision(4) << fraction << ","
                << std::setprecision(2) << mean_exact << ","
                << mean_hll << "," << std_hll << ","
                << mean_hll_plus << "," << std_hll_plus << "\n";
        }
        
        std::cout << "Graph 2 data saved to data/graph2_data.csv" << std::endl;
    }
    
    // =============================
    // 3. Анализ по разным B
    // =============================
    {
        std::ofstream csv("data/b_analysis.csv");
        csv << "B,m,exact_F0,hll_estimate,relative_error,theoretical_error_104,theoretical_error_130,memory_standard,memory_compact\n";
        
        size_t stream_size = 200000;
        RandomStreamGen gen(stream_size, 30, 42);
        size_t exact = exactF0(gen.getStream(), stream_size);
        
        for (int b = 4; b <= 18; ++b) {
            HyperLogLog hll(b, 0);
            HyperLogLogCompact hllCompact(b, 0);
            
            for (const auto& s : gen.getStream()) {
                hll.add(s);
                hllCompact.add(s);
            }
            
            double est = hll.estimate();
            double rel_err = std::abs(est - exact) / exact;
            double theo_104 = 1.04 / std::sqrt(1 << b);
            double theo_130 = 1.3 / std::sqrt(1 << b);
            
            size_t mem_standard = (1 << b) * sizeof(uint8_t);
            size_t mem_compact = ((1 << b) * 6 + 7) / 8;
            
            csv << b << "," << (1 << b) << ","
                << exact << ","
                << std::fixed << std::setprecision(2) << est << ","
                << std::setprecision(6) << rel_err << ","
                << theo_104 << "," << theo_130 << ","
                << mem_standard << "," << mem_compact << "\n";
        }
        
        std::cout << "B analysis data saved to data/b_analysis.csv" << std::endl;
    }
    
    // =============================
    // 4. Проверка равномерности хеш-функции
    // =============================
    {
        std::ofstream csv("data/hash_distribution.csv");
        csv << "bucket,count\n";
        
        const int NUM_BUCKETS = 256;
        std::vector<int> buckets(NUM_BUCKETS, 0);
        
        RandomStreamGen gen(100000, 30, 77);
        HashFuncGen hasher(0);
        
        for (const auto& s : gen.getStream()) {
            uint32_t h = hasher(s);
            buckets[h % NUM_BUCKETS]++;
        }
        
        for (int i = 0; i < NUM_BUCKETS; ++i) {
            csv << i << "," << buckets[i] << "\n";
        }
        
        std::cout << "Hash distribution data saved to data/hash_distribution.csv" << std::endl;
    }
    
    // =============================
    // 5. Сводная таблица ошибок для разных размеров потоков
    // =============================
    {
        std::ofstream csv("data/error_summary.csv");
        csv << "stream_size,exact_F0,hll_estimate,hll_plus_estimate,hll_compact_estimate,"
            << "hll_rel_error,hll_plus_rel_error,hll_compact_rel_error\n";
        
        for (auto sz : stream_sizes) {
            RandomStreamGen gen(sz, 30, 42);
            
            HyperLogLog hll(B, 0);
            HyperLogLogPlus hllPlus(B, 0);
            HyperLogLogCompact hllCompact(B, 0);
            
            for (const auto& s : gen.getStream()) {
                hll.add(s);
                hllPlus.add(s);
                hllCompact.add(s);
            }
            
            size_t exact = exactF0(gen.getStream(), sz);
            double est = hll.estimate();
            double estPlus = hllPlus.estimate();
            double estCompact = hllCompact.estimate();
            
            csv << sz << "," << exact << ","
                << std::fixed << std::setprecision(2)
                << est << "," << estPlus << "," << estCompact << ","
                << std::setprecision(6)
                << std::abs(est - exact) / exact << ","
                << std::abs(estPlus - exact) / exact << ","
                << std::abs(estCompact - exact) / exact << "\n";
            
            std::cout << "Stream " << sz << ": exact=" << exact 
                      << " HLL=" << (int)est 
                      << " HLL++=" << (int)estPlus 
                      << " Compact=" << (int)estCompact << std::endl;
        }
        
        std::cout << "Error summary saved to data/error_summary.csv" << std::endl;
    }
    
    // Информация о памяти
    {
        std::cout << "\n=== Memory Usage Comparison (B=" << B << ") ===" << std::endl;
        HyperLogLog hll(B);
        HyperLogLogCompact hllCompact(B);
        
        size_t mem_standard = (1 << B);
        size_t mem_compact = ((1 << B) * 6 + 7) / 8;
        
        std::cout << "Standard HLL:  " << mem_standard << " bytes (" 
                  << mem_standard / 1024.0 << " KB)" << std::endl;
        std::cout << "Compact HLL:   " << mem_compact << " bytes (" 
                  << mem_compact / 1024.0 << " KB)" << std::endl;
        std::cout << "Saving:        " << (1.0 - (double)mem_compact / mem_standard) * 100 
                  << "%" << std::endl;
    }
    
    return 0;
}
