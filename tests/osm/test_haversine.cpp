#include <gtest/gtest.h>
#include "Haversine.hpp"

using namespace osm;

// TC1: Known distance — London to Paris ~341 km
TEST(Haversine, LondonToParis) {
    double d = haversine::distance(51.5074, -0.1278, 48.8566, 2.3522);
    EXPECT_NEAR(d, 341.0, 5.0);  // within 5 km
}

// TC2: Same point → distance is 0
TEST(Haversine, SamePoint) {
    double d = haversine::distance(22.3149, 87.3105, 22.3149, 87.3105);
    EXPECT_DOUBLE_EQ(d, 0.0);
}

// TC3: Distance is symmetric
TEST(Haversine, IsSymmetric) {
    double d1 = haversine::distance(22.3149, 87.3105, 22.3200, 87.3150);
    double d2 = haversine::distance(22.3200, 87.3150, 22.3149, 87.3105);
    EXPECT_DOUBLE_EQ(d1, d2);
}

// TC4: Distance is always non-negative
TEST(Haversine, AlwaysNonNegative) {
    EXPECT_GE(haversine::distance(0, 0, -10, -10), 0.0);
}

// TC5: Short campus-scale distance (< 1 km) is reasonable
TEST(Haversine, CampusScaleDistance) {
    // Two points ~500m apart on KGP campus
    double d = haversine::distance(22.3149, 87.3105, 22.3194, 87.3098);
    EXPECT_GT(d, 0.4);
    EXPECT_LT(d, 0.7);
}
