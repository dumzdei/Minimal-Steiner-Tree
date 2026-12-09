#include "SteinerAlgorithms.hpp"

#include <GraphStruct.hpp>
#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <numeric>
#include <string>
#include <utility>
#include <vector>

namespace {

    struct IndexDSU {
        std::vector<size_t> parent;

        explicit IndexDSU(size_t n) : parent(n) {
            std::iota(parent.begin(), parent.end(), 0);
        }

        size_t find(size_t x) {
            if (parent[x] != x) {
                parent[x] = find(parent[x]);
            }
            return parent[x];
        }

        bool unite(size_t a, size_t b) {
            a = find(a);
            b = find(b);
            if (a == b) return false;
            parent[b] = a;
            return true;
        }
    };

    struct TempEdge {
        size_t u = 0;
        size_t v = 0;
        int dist = 0;
    };

    int manhattan(const Node* a, const Node* b) {
        return std::abs(a->x - b->x) + std::abs(a->y - b->y);
    }

    bool sameCoords(const Node* a, const Node* b) {
        return a->x == b->x && a->y == b->y;
    }

    int computeMST(const std::vector<Node*>& pts,
        std::vector<std::pair<size_t, size_t>>& outEdges) {
        outEdges.clear();
        const size_t n = pts.size();
        if (n < 2) return 0;

        std::vector<TempEdge> all;
        all.reserve(n * (n - 1) / 2);
        for (size_t i = 0; i < n; ++i) {
            for (size_t j = i + 1; j < n; ++j) {
                all.push_back({ i, j, manhattan(pts[i], pts[j]) });
            }
        }

        std::sort(all.begin(), all.end(),
            [](const TempEdge& a, const TempEdge& b) { return a.dist < b.dist; });

        IndexDSU dsu(n);
        int total = 0;
        outEdges.reserve(n - 1);

        for (const auto& e : all) {
            if (dsu.unite(e.u, e.v)) {
                total += e.dist;
                outEdges.push_back({ e.u, e.v });
                if (outEdges.size() + 1 == n) break;
            }
        }
        return total;
    }

    bool pruneRedundantSteiners(std::vector<Node*>& active,
        std::vector<Node*>& rejected) {
        bool removedAny = false;
        std::vector<std::pair<size_t, size_t>> tree;

        while (true) {
            computeMST(active, tree);
            std::vector<size_t> deg(active.size(), 0);
            for (const auto& [u, v] : tree) {
                ++deg[u];
                ++deg[v];
            }

            bool removedInPass = false;
            for (size_t i = active.size(); i-- > 0;) {
                if (active[i]->steiner && deg[i] <= 2) {
                    rejected.push_back(active[i]);
                    active.erase(active.begin() + static_cast<std::ptrdiff_t>(i));
                    removedInPass = true;
                    removedAny = true;
                }
            }
            if (!removedInPass) break;
        }
        return removedAny;
    }

    Node* getOrCreateCorner(std::vector<Node*>& nodes, int x, int y, size_t& steinerSeq) {
        for (Node* n : nodes) {
            if (n->x == x && n->y == y) return n;
        }
        Node* corner = new Node(x, y);
        corner->steiner = true;
        corner->id = "S_" + std::to_string(steinerSeq++);
        nodes.push_back(corner);
        return corner;
    }

    bool hasUndirectedEdge(const std::vector<Edge*>& edges, const Node* a, const Node* b) {
        for (const Edge* e : edges) {
            if ((sameCoords(e->from, a) && sameCoords(e->to, b)) ||
                (sameCoords(e->from, b) && sameCoords(e->to, a))) {
                return true;
            }
        }
        return false;
    }

    void pushUniqueOrthoEdge(std::vector<Edge*>& out, Node* a, Node* b) {
        if (sameCoords(a, b) || hasUndirectedEdge(out, a, b)) return;
        out.push_back(new Edge(a, b));
    }

} // namespace

void algorithm::Iterative_refinement(Graph* g) {
    if (!g) return;

    std::vector<Node*> active = g->nodes;
    std::vector<Node*> pool = g->CandidateNodesToSteiner;
    std::vector<Node*> rejected;

    std::vector<std::pair<size_t, size_t>> tree;
    int bestCost = computeMST(active, tree);

    size_t steinerSeq = 0;
    while (!pool.empty()) {
        int bestIdx = -1;
        int candidateBestCost = bestCost;

        for (size_t i = 0; i < pool.size(); ++i) {
            Node* cand = pool[i];

            bool duplicate = false;
            for (const Node* n : active) {
                if (sameCoords(n, cand)) {
                    duplicate = true;
                    break;
                }
            }
            if (duplicate) continue;

            active.push_back(cand);
            const int cost = computeMST(active, tree);
            active.pop_back();

            if (cost < candidateBestCost) {
                candidateBestCost = cost;
                bestIdx = static_cast<int>(i);
            }
        }

        if (bestIdx < 0) break;

        Node* chosen = pool[bestIdx];
        pool.erase(pool.begin() + bestIdx);

        chosen->steiner = true;
        if (chosen->id.empty()) {
            chosen->id = "S_" + std::to_string(steinerSeq++);
        }

        active.push_back(chosen);
        pruneRedundantSteiners(active, rejected);
        bestCost = computeMST(active, tree);
    }

    g->nodes = std::move(active);
    g->CandidateNodesToSteiner = std::move(pool);
    g->CandidateNodesToSteiner.insert(g->CandidateNodesToSteiner.end(),
        rejected.begin(), rejected.end());

    g->steiner.clear();
    computeMST(g->nodes, tree);
    g->steiner.reserve(tree.size() * 2);

    for (const auto& [uIdx, vIdx] : tree) {
        Node* u = g->nodes[uIdx];
        Node* v = g->nodes[vIdx];

        if (u->x == v->x || u->y == v->y) {
            pushUniqueOrthoEdge(g->steiner, u, v);
        }
        else {
            Node* corner = getOrCreateCorner(g->nodes, v->x, u->y, steinerSeq);
            pushUniqueOrthoEdge(g->steiner, u, corner);
            pushUniqueOrthoEdge(g->steiner, corner, v);
        }
    }

    g->weight = static_cast<double>(bestCost);
}


