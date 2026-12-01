#include "algorithms/hanan.hpp"
#include "core/GraphStruct.hpp"

#include <algorithm>
#include <cassert>
#include <iostream>
#include <string>
#include <vector>

namespace {

Net make_net() {
    return {
        "N1",
        1.0,
        {
            {"A", "M1", 0, 0},
            {"B", "M1", 0, 2},
            {"C", "M1", 2, 0},
        },
    };
}

bool has_edge(const std::vector<Edge*>& edges, const std::string& first, const std::string& second) {
    return std::any_of(edges.begin(), edges.end(), [&](const Edge* edge) {
        return (edge->from->id == first && edge->to->id == second) ||
               (edge->from->id == second && edge->to->id == first);
    });
}

bool has_node(const std::vector<Node*>& nodes, int x, int y) {
    return std::any_of(nodes.begin(), nodes.end(), [x, y](const Node* node) {
        return node->x == x && node->y == y;
    });
}

}  // namespace

int main() {
    Process process;
    Graph graph(&process, make_net());

    graph.parent = {{"A", "A"}, {"B", "B"}, {"C", "C"}};
    graph.kruskal();
    assert(graph.mst.size() == 2);
    assert(has_edge(graph.mst, "A", "B"));
    assert(has_edge(graph.mst, "A", "C"));

    Graph prim_graph(&process, make_net());
    for (Node* node : prim_graph.nodes) {
        prim_graph.parent[node->id] = node->id;
    }
    for (Edge* edge : prim_graph.edges) {
        prim_graph.adj[edge->from->id].push_back(edge);
        prim_graph.adj[edge->to->id].push_back(edge);
    }
    prim_graph.primma();
    assert(prim_graph.mst.size() == 2);
    assert(prim_graph.weight == 4);

    std::string generation_type = "hanan";
    createCandidateNodesToSteiner(&graph, generation_type);
    assert(graph.CandidateNodesToSteiner.size() == 4);
    assert(has_node(graph.CandidateNodesToSteiner, 0, 0));
    assert(has_node(graph.CandidateNodesToSteiner, 0, 2));
    assert(has_node(graph.CandidateNodesToSteiner, 2, 0));
    assert(has_node(graph.CandidateNodesToSteiner, 2, 2));

    generation_type = "hanan_extended";
    createCandidateNodesToSteiner(&graph, generation_type);
    assert(graph.CandidateNodesToSteiner.size() == 4 + graph.mst.size());

    std::cout << "AlgorithmTests passed\n";
    return 0;
}
