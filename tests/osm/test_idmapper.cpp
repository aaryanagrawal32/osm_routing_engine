#include <gtest/gtest.h>
#include "IDMapper.hpp"

using namespace osm;

// TC1: First ID gets dense ID 0
TEST(IDMapper, FirstIDIsZero) {
    IDMapper m;
    EXPECT_EQ(m.getOrCreate(9999999999LL), 0);
}

// TC2: Same OSM ID always returns same dense ID
TEST(IDMapper, SameIDReturnsSameDense) {
    IDMapper m;
    int first  = m.getOrCreate(123456789LL);
    int second = m.getOrCreate(123456789LL);
    EXPECT_EQ(first, second);
}

// TC3: Different OSM IDs get different dense IDs
TEST(IDMapper, DifferentIDsGetDifferentDense) {
    IDMapper m;
    int a = m.getOrCreate(111LL);
    int b = m.getOrCreate(222LL);
    EXPECT_NE(a, b);
}

// TC4: Round-trip conversion
TEST(IDMapper, RoundTrip) {
    IDMapper m;
    long long original = 4294967296LL;
    int dense = m.getOrCreate(original);
    EXPECT_EQ(m.getOSM(dense), original);
}

// TC5: Size tracks correctly
TEST(IDMapper, SizeTracksCorrectly) {
    IDMapper m;
    m.getOrCreate(1LL);
    m.getOrCreate(2LL);
    m.getOrCreate(1LL);  // duplicate
    EXPECT_EQ(m.size(), 2);
}
