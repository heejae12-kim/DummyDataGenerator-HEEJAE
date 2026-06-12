#pragma once
#include <random>
#include <string>
#include <vector>

// 간단한 날짜 구조체 (SQLite TEXT 저장용)
struct Date {
    int y = 2025, m = 1, d = 1;
    Date        addDays(int n) const;
    std::string str()          const;
};

inline Date baseDate() { return {2025, 1, 1}; }

class RandomUtil {
public:
    explicit RandomUtil(unsigned seed = 42) : rng_(seed) {}

    int  randInt(int lo, int hi);
    bool chance(double p);

    // 2025-01-01 + rand[lo, hi] 일
    Date randDate(int offsetLo, int offsetHi);

    template<typename T>
    const T& randElem(const std::vector<T>& v) {
        return v[randInt(0, static_cast<int>(v.size()) - 1)];
    }

private:
    std::mt19937 rng_;
};
