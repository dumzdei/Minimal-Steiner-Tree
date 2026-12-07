#include "SteinerAlgorithms.hpp"

/** @file iterative_refinement.cpp
 * @brief Р РµР°Р»РёР·Р°С†РёСЏ РёС‚РµСЂР°С‚РёРІРЅРѕРіРѕ СѓР»СѓС‡С€РµРЅРёСЏ РґРµСЂРµРІР° РЁС‚РµР№РЅРµСЂР°.
 */

/** @brief Р’СЂРµРјРµРЅРЅР°СЏ СЃРёСЃС‚РµРјР° РЅРµРїРµСЂРµСЃРµРєР°СЋС‰РёС…СЃСЏ РјРЅРѕР¶РµСЃС‚РІ, РёРЅРґРµРєСЃРёСЂРѕРІР°РЅРЅР°СЏ СѓР·Р»Р°РјРё. */
struct NodeDSU {
    std::unordered_map<Node*, Node*> parent;

    Node* find(Node* v) {
        auto it = parent.find(v);
        if (it == parent.end()) {
            return parent[v] = v;
        }
        if (it->second == v) {
            return v;
        }
        return it->second = find(it->second);
    }

    bool unite(Node* a, Node* b) {
        Node* root_a = find(a);
        Node* root_b = find(b);
        if (root_a != root_b) {
            parent[root_a] = root_b;
            return true;
        }
        return false;
    }
};

/** @brief РЎС‚СЂРѕРёС‚ MST РїРѕР»РЅРѕРіРѕ РіСЂР°С„Р° РїРѕ С‚РµРєСѓС‰РµРјСѓ РЅР°Р±РѕСЂСѓ Р°РєС‚РёРІРЅС‹С… СѓР·Р»РѕРІ.
 * @param graph Р“СЂР°С„, РІ РєРѕС‚РѕСЂРѕРј Р·Р°РјРµРЅСЏСЋС‚СЃСЏ `mst` Рё СЃСѓРјРјР°СЂРЅС‹Р№ РІРµСЃ.
 */
void rebuild_mst_for_current_nodes(Graph* graph) {
    struct TempEdge {
        Node* u;
        Node* v;
        int dist;
        bool operator<(const TempEdge& other) const {
            return dist < other.dist;
        }
    };

    size_t n = graph->nodes.size();
    if (n < 2) {
        graph->mst.clear();
        graph->weight = 0.0;
        return;
    }

    std::vector<TempEdge> pool;
    pool.reserve(n * (n - 1) / 2);

    for (size_t i = 0; i < n; ++i) {
        for (size_t j = i + 1; j < n; ++j) {
            int dist = std::abs(graph->nodes[i]->x - graph->nodes[j]->x) +
                std::abs(graph->nodes[i]->y - graph->nodes[j]->y);
            pool.push_back({ graph->nodes[i], graph->nodes[j], dist });
        }
    }

    std::sort(pool.begin(), pool.end());

    NodeDSU dsu;
    graph->mst.clear();
    int total_weight = 0;

    for (const auto& te : pool) {
        if (dsu.unite(te.u, te.v)) {
            Edge* new_edge = new Edge(te.u, te.v);
            graph->edges.push_back(new_edge);
            graph->mst.push_back(new_edge);
            total_weight += te.dist;
            if (graph->mst.size() == n - 1) {
                break;
            }
        }
    }
    graph->weight = static_cast<double>(total_weight);
}

/** @brief РЈРґР°Р»СЏРµС‚ РЅРµС‚РµСЂРјРёРЅР°Р»СЊРЅС‹Рµ СѓР·Р»С‹ СЃС‚РµРїРµРЅРё РЅРµ Р±РѕР»РµРµ РґРІСѓС….
 * @param graph РћР±СЂР°Р±Р°С‚С‹РІР°РµРјС‹Р№ РіСЂР°С„.
 * @param initial_terminal_count Р§РёСЃР»Рѕ С‚РµСЂРјРёРЅР°Р»РѕРІ РІ РЅР°С‡Р°Р»Рµ СѓС‚РѕС‡РЅРµРЅРёСЏ.
 */
void prune_useless_steiner_nodes(Graph* graph, size_t initial_terminal_count) {
    bool changed = true;
    while (changed) {
        changed = false;

        std::unordered_map<Node*, int> degree;
        for (Edge* e : graph->mst) {
            degree[e->from]++;
            degree[e->to]++;
        }

        // РћР±СЂР°Р±Р°С‚С‹РІР°СЋС‚СЃСЏ С‚РѕР»СЊРєРѕ РґРѕР±Р°РІР»РµРЅРЅС‹Рµ РЅРµС‚РµСЂРјРёРЅР°Р»СЊРЅС‹Рµ СѓР·Р»С‹.
        for (size_t i = graph->nodes.size(); i > initial_terminal_count; --i) {
            size_t idx = i - 1;
            Node* steiner = graph->nodes[idx];

            if (degree[steiner] <= 2) {
                // РЈРґР°Р»С‘РЅРЅС‹Р№ РєР°РЅРґРёРґР°С‚ Р±РѕР»СЊС€Рµ РЅРµ СЏРІР»СЏРµС‚СЃСЏ С‡Р°СЃС‚СЊСЋ Р°РєС‚РёРІРЅРѕРіРѕ РіСЂР°С„Р°.
                graph->nodes.erase(graph->nodes.begin() + idx);
                                // Р’РѕР·РІСЂР°С‰Р°РµС‚СЃСЏ РІ РїСѓР» РєР°РЅРґРёРґР°С‚РѕРІ, РєРѕС‚РѕСЂС‹Рј РІР»Р°РґРµРµС‚ Graph.
                graph->CandidateNodesToSteiner.push_back(steiner);

                rebuild_mst_for_current_nodes(graph);
                changed = true;
                break;
            }
        }
    }
}

/** @brief РћС†РµРЅРёРІР°РµС‚ РІРµСЃ MST РїРѕСЃР»Рµ РїСЂРёСЃРѕРµРґРёРЅРµРЅРёСЏ РѕРґРЅРѕРіРѕ РєР°РЅРґРёРґР°С‚Р°.
 * @param active_nodes РўРµРєСѓС‰РёР№ РЅР°Р±РѕСЂ Р°РєС‚РёРІРЅС‹С… СѓР·Р»РѕРІ.
 * @param current_mst Р С‘Р±СЂР° С‚РµРєСѓС‰РµРіРѕ MST.
 * @param candidate РџСЂРѕРІРµСЂСЏРµРјС‹Р№ РєР°РЅРґРёРґР°С‚ РЁС‚РµР№РЅРµСЂР°.
 * @param out_tree_pairs РџРѕР»СѓС‡Р°РµС‚ РїР°СЂС‹ РєРѕРЅС†РѕРІ СЂС‘Р±РµСЂ РѕС†РµРЅС‘РЅРЅРѕРіРѕ РґРµСЂРµРІР°.
 * @return РЎСѓРјРјР°СЂРЅР°СЏ РјР°РЅС…СЌС‚С‚РµРЅСЃРєР°СЏ РґР»РёРЅР° РѕС†РµРЅС‘РЅРЅРѕРіРѕ MST.
 */
int evaluate_candidate_mst(
    const std::vector<Node*>& active_nodes,
    const std::vector<Edge*>& current_mst,
    Node* candidate,
    std::vector<std::pair<Node*, Node*>>& out_tree_pairs)
{
    struct TempEdge {
        Node* u;
        Node* v;
        int dist;
        bool operator<(const TempEdge& other) const {
            return dist < other.dist;
        }
    };

    std::vector<TempEdge> pool;
    pool.reserve(current_mst.size() + active_nodes.size());

    // РЎРѕС…СЂР°РЅСЏРµРј СЂС‘Р±СЂР° С‚РµРєСѓС‰РµРіРѕ MST.
    for (Edge* e : current_mst) {
        pool.push_back({ e->from, e->to, e->distance });
    }

    // РЎРѕРµРґРёРЅСЏРµРј РєР°РЅРґРёРґР°С‚Р° СЃРѕ РІСЃРµРјРё Р°РєС‚РёРІРЅС‹РјРё СѓР·Р»Р°РјРё.
    for (Node* n : active_nodes) {
        int dist = std::abs(n->x - candidate->x) + std::abs(n->y - candidate->y);
        pool.push_back({ n, candidate, dist });
    }

    std::sort(pool.begin(), pool.end());

    NodeDSU dsu;
    out_tree_pairs.clear();
    out_tree_pairs.reserve(active_nodes.size());

    int total_weight = 0;
    const size_t target_edges = active_nodes.size(); // РџРѕСЃР»Рµ РґРѕР±Р°РІР»РµРЅРёСЏ СѓР·Р»Р° С‚СЂРµР±СѓРµС‚СЃСЏ N СЂС‘Р±РµСЂ.

    for (const auto& te : pool) {
        if (dsu.unite(te.u, te.v)) {
            out_tree_pairs.emplace_back(te.u, te.v);
            total_weight += te.dist;
            if (out_tree_pairs.size() == target_edges) {
                break;
            }
        }
    }

    return total_weight;
}

/** @brief РС‚РµСЂР°С‚РёРІРЅРѕ РґРѕР±Р°РІР»СЏРµС‚ РєР°РЅРґРёРґР°С‚Р° СЃ РјР°РєСЃРёРјР°Р»СЊРЅС‹Рј РїРѕР»РѕР¶РёС‚РµР»СЊРЅС‹Рј РІС‹РёРіСЂС‹С€РµРј. */
void algorithm::Iterative_refinement(Graph* graph_) {
    if (graph_->nodes.size() < 3 || graph_->CandidateNodesToSteiner.empty()) {
        return;
    }

    // Запоминаем количество исходных терминалов, чтобы не удалить их при прунинге
    const size_t initial_terminal_count = graph_->nodes.size();

    // Подсчитываем точный целочисленный вес исходного MST
    int current_weight = 0;
    for (Edge* e : graph_->mst) {
        current_weight += e->distance;
    }
    graph_->weight = static_cast<double>(current_weight);

    // Итеративный цикл I1S
    while (true) {
        int best_cand_idx = -1;
        int best_gain = 0; // Ищем строго положительное уменьшение длины (> 0)
        std::vector<std::pair<Node*, Node*>> best_mst_pairs;
        std::vector<std::pair<Node*, Node*>> temp_pairs;

        // 1. Перебираем всех доступных кандидатов в точки Штейнера
        for (size_t i = 0; i < graph_->CandidateNodesToSteiner.size(); ++i) {
            Node* cand = graph_->CandidateNodesToSteiner[i];
            if (!cand) continue;

            int new_weight = evaluate_candidate_mst(
                graph_->nodes,
                graph_->mst,
                cand,
                temp_pairs
            );

            int gain = current_weight - new_weight;
            if (gain > best_gain) {
                best_gain = gain;
                best_cand_idx = static_cast<int>(i);
                best_mst_pairs = temp_pairs;
            }
        }

        // Если ни одна точка Штейнера не уменьшила длину дерева — завершаем работу
        if (best_cand_idx == -1) {
            break;
        }

        // 2. Переносим лучшего кандидата из CandidateNodesToSteiner в graph->nodes
        Node* chosen_steiner = graph_->CandidateNodesToSteiner[best_cand_idx];
        graph_->CandidateNodesToSteiner.erase(graph_->CandidateNodesToSteiner.begin() + best_cand_idx);
        graph_->nodes.push_back(chosen_steiner);

        // 3. Обновляем graph->steiner и сохраняем новые рёбра в graph->edges
        // Используем кэш существующих рёбер, чтобы не плодить дубликаты в graph->edges
        graph_->steiner.clear();
        for (const auto& p : best_mst_pairs) {
            Edge* found_edge = nullptr;
            for (Edge* existing : graph_->edges) {
                if ((existing->from == p.first && existing->to == p.second) ||
                    (existing->from == p.second && existing->to == p.first)) {
                    found_edge = existing;
                    break;
                }
            }

            if (!found_edge) {
                found_edge = new Edge(p.first, p.second);
                graph_->edges.push_back(found_edge);
            }
            graph_->steiner.push_back(found_edge);
        }

        current_weight -= best_gain;
        graph_->weight = static_cast<double>(current_weight);

        // 4. Удаляем точки Штейнера, которые после перестройки дерева стали транзитным узлом (степень <= 2)
        prune_useless_steiner_nodes(graph_, initial_terminal_count);

        // Синхронизируем current_weight после возможного прунинга
        current_weight = static_cast<int>(graph_->weight);
    }

}