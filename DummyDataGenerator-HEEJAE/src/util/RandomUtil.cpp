#include "RandomUtil.h"
#include <format>

static constexpr int DOM[13] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
static bool isLeap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }
static int  dom(int m, int y) { return DOM[m] + (m == 2 && isLeap(y) ? 1 : 0); }

Date Date::addDays(int n) const {
    Date r = *this;
    r.d += n;
    while (r.d > dom(r.m, r.y)) { r.d -= dom(r.m, r.y); if (++r.m > 12) { r.m = 1; r.y++; } }
    while (r.d < 1)              { if (--r.m < 1) { r.m = 12; r.y--; }  r.d += dom(r.m, r.y); }
    return r;
}

std::string Date::str() const {
    return std::format("{:04d}-{:02d}-{:02d}", y, m, d);
}

int RandomUtil::randInt(int lo, int hi) {
    return std::uniform_int_distribution<int>(lo, hi)(rng_);
}

bool RandomUtil::chance(double p) {
    return std::uniform_real_distribution<double>(0.0, 1.0)(rng_) < p;
}

Date RandomUtil::randDate(int offsetLo, int offsetHi) {
    return baseDate().addDays(randInt(offsetLo, offsetHi));
}
