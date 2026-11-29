#include <map>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <algorithm>
#include "hanan.hpp"
//#include "GraphStruct.hpp"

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

void Graph::createCandidateNodesToSteiner(std::string& GenerateType)
{
	if (GenerateType == "hanan")
	{
		std::set<int> xSet = {};
		std::set<int> ySet = {};
		//createHanan;
		for (Node* node : this->nodes)
		{
			xSet.insert(node->x);
			ySet.insert(node->y);
		}
		std::vector<int> xValues(xSet.begin(), xSet.end());
		std::vector<int> yValues(ySet.begin(), ySet.end());
		for (const auto& x_ : xValues) {
			for (const auto& y_ : yValues) {
				bool have = false;
				Node* point = new Node( x_, y_ );
				for (Node* _node : this->nodes) {
					if (_node == point) {
						have = true;
						break;
					}
				}
				if (!have)
					this->CandidateNodesToSteiner.push_back(point);
			}
		}
		xSet.clear();
		ySet.clear();
		xValues.clear();
		yValues.clear();
	}
	else if (GenerateType == "hanan_extended")
	{//create hanan + 1/2 mst
		for (const Edge* _edge : this->mst)
		{
			Node* point = new Node( (_edge->from->x + _edge->to->x) / 2 , 
						(_edge->from->x + _edge->to->x) / 2);
			this->CandidateNodesToSteiner.push_back(point);
		}
	}
	else if (GenerateType == "grid_all")
	{
		//create all nodes:
	}
}

// Пересчёт MST только на текущих вершинах graph->nodes (используется при прунинге)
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

// Удаление вырожденных точек Штейнера (степень <= 2), которые стали лишними
void prune_useless_steiner_nodes(Graph* graph, size_t initial_terminal_count) {
    bool changed = true;
    while (changed) {
        changed = false;

        std::unordered_map<Node*, int> degree;
        for (Edge* e : graph->mst) {
            degree[e->from]++;
            degree[e->to]++;
        }

        // Проверяем только добавленные точки Штейнера (индексы >= initial_terminal_count)
        for (size_t i = graph->nodes.size(); i > initial_terminal_count; --i) {
            size_t idx = i - 1;
            Node* steiner = graph->nodes[idx];

            if (degree[steiner] <= 2) {
                // Удаляем из активных вершин графа (сам объект остаётся валидным для старых рёбер в graph->edges)
                graph->nodes.erase(graph->nodes.begin() + idx);
                // Возвращаем в пул кандидатов, так как в комментариях указано, что там владеют удалением
                graph->CandidateNodesToSteiner.push_back(steiner);

                rebuild_mst_for_current_nodes(graph);
                changed = true;
                break;
            }
        }
    }
}

// Расчёт веса MST для текущего дерева + одного кандидата (без аллокаций в куче)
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

    // 1. Добавляем рёбра текущего MST
    for (Edge* e : current_mst) {
        pool.push_back({ e->from, e->to, e->distance });
    }

    // 2. Добавляем рёбра от кандидата ко всем текущим вершинам (манхэттенское расстояние)
    for (Node* n : active_nodes) {
        int dist = std::abs(n->x - candidate->x) + std::abs(n->y - candidate->y);
        pool.push_back({ n, candidate, dist });
    }

    std::sort(pool.begin(), pool.end());

    NodeDSU dsu;
    out_tree_pairs.clear();
    out_tree_pairs.reserve(active_nodes.size());

    int total_weight = 0;
    size_t target_edges = active_nodes.size(); // (N + 1) вершин -> N рёбер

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

void Graph::buildI1STree() {
    if ( this->nodes.size() < 3 || this->CandidateNodesToSteiner.empty()) {
        return;
    }

    // Запоминаем количество исходных терминалов, чтобы не удалить их при прунинге
    const size_t initial_terminal_count = this->nodes.size();

    // Подсчитываем точный целочисленный вес исходного MST
    int current_weight = 0;
    for (Edge* e : this->mst) {
        current_weight += e->distance;
    }
    this->weight = static_cast<double>(current_weight);

    // Итеративный цикл I1S
    while (true) {
        int best_cand_idx = -1;
        int best_gain = 0; // Ищем строго положительное уменьшение длины (> 0)
        std::vector<std::pair<Node*, Node*>> best_mst_pairs;
        std::vector<std::pair<Node*, Node*>> temp_pairs;

        // 1. Перебираем всех доступных кандидатов в точки Штейнера
        for (size_t i = 0; i < this->CandidateNodesToSteiner.size(); ++i) {
            Node* cand = this->CandidateNodesToSteiner[i];
            if (!cand) continue;

            int new_weight = evaluate_candidate_mst(
                this->nodes,
                this->mst,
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
        Node* chosen_steiner = this->CandidateNodesToSteiner[best_cand_idx];
        this->CandidateNodesToSteiner.erase(this->CandidateNodesToSteiner.begin() + best_cand_idx);
        this->nodes.push_back(chosen_steiner);

        // 3. Обновляем graph->mst и сохраняем новые рёбра в graph->edges
        // Используем кэш существующих рёбер, чтобы не плодить дубликаты в graph->edges
        this->mst.clear();
        for (const auto& p : best_mst_pairs) {
            Edge* found_edge = nullptr;
            for (Edge* existing : this->edges) {
                if ((existing->from == p.first && existing->to == p.second) ||
                    (existing->from == p.second && existing->to == p.first)) {
                    found_edge = existing;
                    break;
                }
            }

            if (!found_edge) {
                found_edge = new Edge(p.first, p.second);
                this->edges.push_back(found_edge);
            }
            this->mst.push_back(found_edge);
        }

        current_weight -= best_gain;
        this->weight = static_cast<double>(current_weight);

        // 4. Удаляем точки Штейнера, которые после перестройки дерева стали транзитным узлом (степень <= 2)
        prune_useless_steiner_nodes(this, initial_terminal_count);

        // Синхронизируем current_weight после возможного прунинга
        current_weight = static_cast<int>(this->weight);
    }

}