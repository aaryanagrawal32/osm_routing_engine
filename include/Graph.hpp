#pragma once

#include <unordered_map>
#include <vector>
#include <algorithm>

/**
 * @brief Generic Graph data structure using an adjacency list.
 * 
 * @tparam NodeType Type of the node identifier (e.g., int, string).
 * @tparam WeightType Type of the edge weight (e.g., double, int). Defaults to double.
 */
template <typename NodeType, typename WeightType = double>
class Graph {
public:
    struct Edge {
        NodeType to;
        WeightType weight;
    };

private:
    std::unordered_map<NodeType, std::vector<Edge>> adj_list_;
    int edge_count_ = 0;

public:
    /**
     * @brief Adds a node to the graph if it doesn't already exist.
     * Time Complexity: O(1) on average.
     * @param u Node to add.
     */
    void addNode(NodeType u) {
        if (!hasNode(u)) {
            adj_list_[u] = std::vector<Edge>();
        }
    }

    /**
     * @brief Adds an edge between two nodes.
     * Time Complexity: O(1) on average.
     * @param u Source node.
     * @param v Destination node.
     * @param weight Weight of the edge.
     * @param bidirectional If true, adds an edge from v to u as well. Default is true.
     */
    void addEdge(NodeType u, NodeType v, WeightType weight = 1, bool bidirectional = true) {
        addNode(u);
        addNode(v);
        
        adj_list_[u].push_back({v, weight});
        edge_count_++;
        
        if (bidirectional) {
            adj_list_[v].push_back({u, weight});
            edge_count_++;
        }
    }

    /**
     * @brief Checks if a node exists in the graph.
     * Time Complexity: O(1) on average.
     */
    bool hasNode(NodeType u) const {
        return adj_list_.find(u) != adj_list_.end();
    }

    /**
     * @brief Checks if a directed edge exists from u to v.
     * Time Complexity: O(E) where E is the out-degree of u.
     */
    bool hasEdge(NodeType u, NodeType v) const {
        auto it = adj_list_.find(u);
        if (it != adj_list_.end()) {
            for (const auto& edge : it->second) {
                if (edge.to == v) {
                    return true;
                }
            }
        }
        return false;
    }

    /**
     * @brief Returns a reference to the outgoing edges from node u.
     * Time Complexity: O(1) on average.
     * Edge case: Returns an empty static vector if node doesn't exist.
     */
    const std::vector<Edge>& neighbors(NodeType u) const {
        auto it = adj_list_.find(u);
        if (it != adj_list_.end()) {
            return it->second;
        }
        static const std::vector<Edge> empty;
        return empty;
    }

    /**
     * @brief Returns the total number of nodes in the graph.
     */
    int nodeCount() const {
        return adj_list_.size();
    }

    /**
     * @brief Returns the total number of directed edges in the graph.
     */
    int edgeCount() const {
        return edge_count_;
    }

    /**
     * @brief Returns a vector containing all nodes in the graph.
     * Time Complexity: O(N) where N is the number of nodes.
     */
    std::vector<NodeType> getAllNodes() const {
        std::vector<NodeType> nodes;
        nodes.reserve(adj_list_.size());
        for (const auto& pair : adj_list_) {
            nodes.push_back(pair.first);
        }
        return nodes;
    }
};
