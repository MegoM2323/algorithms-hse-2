#pragma once
#include <string>
#include <vector>
#include <random>
#include <algorithm>

class RandomStreamGen {
public:
    RandomStreamGen(size_t stream_size, size_t max_str_len = 30, unsigned seed = 42)
        : stream_size_(stream_size), max_str_len_(max_str_len), gen_(seed) {
        
        static const std::string charset =
            "abcdefghijklmnopqrstuvwxyz"
            "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
            "0123456789-";
        charset_ = charset;
        
        generate();
    }

    const std::vector<std::string>& getStream() const { return stream_; }
    
    size_t size() const { return stream_.size(); }

    // Возвращает подпоток [0, fraction * size), где fraction ∈ (0, 1]
    std::vector<std::string> getSubstream(double fraction) const {
        size_t count = static_cast<size_t>(fraction * stream_.size());
        if (count == 0) count = 1;
        if (count > stream_.size()) count = stream_.size();
        return std::vector<std::string>(stream_.begin(), stream_.begin() + count);
    }

    // Возвращает подпоток [0, count)
    std::vector<std::string> getSubstream(size_t count) const {
        if (count > stream_.size()) count = stream_.size();
        return std::vector<std::string>(stream_.begin(), stream_.begin() + count);
    }

private:
    void generate() {
        std::uniform_int_distribution<size_t> len_dist(1, max_str_len_);
        std::uniform_int_distribution<size_t> char_dist(0, charset_.size() - 1);
        
        stream_.reserve(stream_size_);
        for (size_t i = 0; i < stream_size_; ++i) {
            size_t len = len_dist(gen_);
            std::string s(len, ' ');
            for (size_t j = 0; j < len; ++j) {
                s[j] = charset_[char_dist(gen_)];
            }
            stream_.push_back(std::move(s));
        }
    }

    size_t stream_size_;
    size_t max_str_len_;
    std::mt19937 gen_;
    std::string charset_;
    std::vector<std::string> stream_;
};
