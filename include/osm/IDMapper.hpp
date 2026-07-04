#pragma once

#include <unordered_map>
#include <vector>
#include <stdexcept>

namespace osm {

/**
 * @file IDMapper.hpp
 * @brief Compresses sparse OSM node IDs to dense array indices.
 *
 * THE PROBLEM:
 * OSM node IDs are 64-bit integers assigned globally and are very sparse.
 * Example IDs: 4294967296, 7823641092, 9000000001
 * If used directly as array indices: array[9000000001] would require
 * ~72 GB of memory for a single array. Completely infeasible.
 *
 * THE SOLUTION:
 * As we encounter OSM IDs during parsing, we assign them sequential
 * dense indices: 0, 1, 2, 3...
 * We maintain two maps:
 *   osm_to_dense: long long → int   (for lookup during parsing)
 *   dense_to_osm: int → long long   (for output/debugging)
 *
 * RESULT:
 * A city with 500,000 nodes uses indices 0-499,999.
 * Memory: O(N) instead of O(max_osm_id). Cache-friendly adjacency list.
 *
 * ANALOGY:
 * Like a student roll number system — students have unique national IDs
 * (sparse, huge) but within a class they get roll numbers 1, 2, 3...
 * (dense, small). You map between them as needed.
 */
class IDMapper {
    std::unordered_map<long long, int> osm_to_dense_;
    std::vector<long long>             dense_to_osm_;
    int                                next_id_ = 0;

public:
    /**
     * @brief Get or create dense ID for an OSM ID.
     *
     * If osm_id seen before: return existing dense ID.
     * If new: assign next available dense ID, store mapping, return it.
     *
     * Time complexity: O(1) average (unordered_map lookup/insert)
     */
    int getOrCreate(long long osm_id) {
        auto it = osm_to_dense_.find(osm_id);
        if (it != osm_to_dense_.end()) {
            return it->second;
        }
        
        int dense_id = next_id_++;
        osm_to_dense_[osm_id] = dense_id;
        dense_to_osm_.push_back(osm_id);
        return dense_id;
    }

    /**
     * @brief Look up dense ID for existing OSM ID.
     * @throws std::out_of_range if osm_id not registered
     */
    int getDense(long long osm_id) const {
        auto it = osm_to_dense_.find(osm_id);
        if (it != osm_to_dense_.end()) {
            return it->second;
        }
        throw std::out_of_range("OSM ID not registered in IDMapper.");
    }

    /**
     * @brief Look up original OSM ID from dense ID.
     * @throws std::out_of_range if dense_id out of range
     */
    long long getOSM(int dense_id) const {
        if (dense_id < 0 || dense_id >= static_cast<int>(dense_to_osm_.size())) {
            throw std::out_of_range("Dense ID out of range in IDMapper.");
        }
        return dense_to_osm_[dense_id];
    }

    /** @brief Total number of mapped nodes */
    int size() const {
        return next_id_;
    }

    /** @brief Check if an OSM ID has been registered */
    bool contains(long long osm_id) const {
        return osm_to_dense_.find(osm_id) != osm_to_dense_.end();
    }
};

} // namespace osm
