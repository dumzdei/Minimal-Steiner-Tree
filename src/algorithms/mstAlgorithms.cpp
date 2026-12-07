#include "mstAlgorithms.hpp"

/** @file mstAlgorithms.cpp
 * @brief Реализации алгоритмов минимального остовного дерева.
 */

/** @brief Сравнивает рёбра по неубыванию манхэттенской длины. */
bool compare(const Edge* _edge1, const Edge* _edge2)
{
	return _edge1->distance < _edge2->distance;
}

void mst::Kruskal(Graph* graph_)
{
	std::sort(graph_->edges.begin(), graph_->edges.end(), compare);

	for (Edge* edge : graph_->edges)
	{
		std::string uRep = graph_->find_set(edge->from->id);
		std::string vRep = graph_->find_set(edge->to->id);
		if (uRep != vRep) {
			graph_->mst.push_back(edge);
			graph_->union_set(uRep, vRep);
		}
		else continue;
	}
}

struct CompareEdges
{
	bool operator()(const Edge* e1, const Edge* e2) const {
		return e1->distance > e2->distance;
	}
};

std::string& Graph::find_set(std::string& i)
{
	if (i == parent[i])
		return i;
	else
		return find_set(parent[i]);
}

void Graph::union_set(std::string u, std::string v)
{
	parent[u] = v;
}


void mst::Primma(Graph* graph_)
{
	std::unordered_set<std::string> visited;
	std::priority_queue<Edge*, std::vector<Edge*>, CompareEdges> pq;

	Edge zero_edge = Edge(graph_->nodes[0], graph_->nodes[0]);

	pq.push(&zero_edge);

	graph_->weight = 0;

	while (!pq.empty()) {
		Edge* current = pq.top();
		pq.pop();

		Node* u = current->to;

		if (visited.count(u->id)) continue;

		visited.insert(u->id);
		graph_->weight += current->distance;

		if (current->from->id != current->to->id) {
			graph_->mst.push_back(current);
		}

		auto it = graph_->adj.find(u->id);
		if (it != graph_->adj.end()) {
			for (Edge* edge : it->second) {
				if (visited.count(edge->to->id) == 0) {
					pq.push(edge);

				}
			}
		}
	}
	visited.clear();
}
;