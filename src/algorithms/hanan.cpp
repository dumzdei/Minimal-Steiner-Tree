#include <set>
#include <limits>

#include "./GraphStruct.hpp"
#include "SteinerAlgorithms.hpp"

/** @file hanan.cpp
 * @brief Реализация Hanan-кандидатов и greedy/exact построителей.
 */

namespace
{
    /** @brief Целочисленная точка сетки Hanan без идентификатора узла. */
    struct GridPoint
    {
        int x;
        int y;
    };

    bool operator==(const GridPoint& left, const GridPoint& right)
    {
        return left.x == right.x && left.y == right.y;
    }

    /** @brief Добавляет два ортогональных сегмента между точками через перегиб. */
    void addLForm(Graph* graph, const GridPoint& from, const GridPoint& to, const GridPoint& bend)
    {
        if (!(from == bend)) {
            graph->steiner.push_back(new Edge(new Node(from.x, from.y), new Node(bend.x, bend.y)));
        }
        if (!(to == bend)) {
            graph->steiner.push_back(new Edge(new Node(to.x, to.y), new Node(bend.x, bend.y)));
        }
    }

    /** @brief Строит Prim-MST для точек и при необходимости возвращает его индексы. */
    int buildMst(const std::vector<GridPoint>& points, std::vector<std::pair<size_t, size_t>>* tree)
    {
        if (points.empty()) {
            return 0;
        }

        const size_t count = points.size();
        std::vector<int> minDistance(count, std::numeric_limits<int>::max());
        std::vector<size_t> parent(count, count);
        std::vector<bool> inTree(count, false);
        minDistance[0] = 0;
        int totalLength = 0;

        for (size_t step = 0; step < count; ++step) {
            size_t current = count;
            for (size_t point = 0; point < count; ++point) {
                if (!inTree[point] && (current == count || minDistance[point] < minDistance[current])) {
                    current = point;
                }
            }

            inTree[current] = true;
            totalLength += minDistance[current];
            if (tree != nullptr && parent[current] != count) {
                tree->push_back({ parent[current], current });
            }

            for (size_t point = 0; point < count; ++point) {
                if (inTree[point]) {
                    continue;
                }

                const int distance = std::abs(points[current].x - points[point].x)
                    + std::abs(points[current].y - points[point].y);
                if (distance < minDistance[point]) {
                    minDistance[point] = distance;
                    parent[point] = current;
                }
            }
        }

        return totalLength;
    }
}

/** @brief Формирует кандидатов в пересечениях координат терминалов.
 * @param GenerateType Режим генерации: `hanan`, `hanan_extended` или `grid_all`.
 */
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
/** @brief Выбирает ближайший терминал и соответствующий угол прямоугольника. */
std::pair<Node*, Node*> findClosestNode(const BBbox& box_, std::set<Node*>& unvisitedSet) {
	if (unvisitedSet.empty()) return { nullptr, nullptr };

	Node* closestTerminal = nullptr;
	double minDist = 10000000;
	int MinIndex = 0;

	for (Node* node : unvisitedSet) {
		if (!node) continue;

		double arr[4] = {
			std::abs(box_.min.x - node->x) + std::abs(box_.min.y - node->y),
			std::abs(box_.min.x - node->x) + std::abs(box_.max.y - node->y),
			std::abs(box_.max.x - node->x) + std::abs(box_.min.y - node->y),
			std::abs(box_.max.x - node->x) + std::abs(box_.max.y - node->y)
		};

		double minVal = arr[0];
		int index = 0;

		for (int i = 1; i < 4; i++) {
			if (arr[i] < minVal) {
				minVal = arr[i];
				index = i;
			}
		}

		if (minVal < minDist) {
			minDist = minVal;
			closestTerminal = node;
			MinIndex = index;
		}
	}

	Node* steinerPoint = nullptr;
	switch (MinIndex) {
	case 0: steinerPoint = new Node(box_.min.x, box_.min.y); break;
	case 1: steinerPoint = new Node(box_.min.x, box_.max.y); break;
	case 2: steinerPoint = new Node(box_.max.x, box_.min.y); break;
	case 3: steinerPoint = new Node(box_.max.x, box_.max.y); break;
	}

	return { steinerPoint, closestTerminal };
}



/** @brief Строит дерево, последовательно присоединяя ближайшие к bbox терминалы. */
void algorithm::Hanan_grid_greedy(Graph* graph) {

	Node* startTerminalA = graph->mst[0]->from;
	Node* startTerminalB = graph->mst[0]->to;
	BBbox currentbbAB = { *startTerminalA, *startTerminalB };

	std::set<Node*> unvisitedNodes_(graph->nodes.begin(), graph->nodes.end());
	unvisitedNodes_.erase(startTerminalA);
	unvisitedNodes_.erase(startTerminalB);

	auto addGreedyLForm = [&](Node* termA, Node* termB, Node* steiner) {
		const bool isSameAsA = *termA == *steiner;
		const bool isSameAsB = *termB == *steiner;
		const GridPoint bend = (isSameAsA || isSameAsB)
			? GridPoint{ termA->x, termB->y }
			: GridPoint{ steiner->x, steiner->y };
		addLForm(graph, { termA->x, termA->y }, { termB->x, termB->y }, bend);
	};

	while (!unvisitedNodes_.empty()) {
		auto [steinerPoint, closestTerminal] = findClosestNode(currentbbAB, unvisitedNodes_);
		if (!steinerPoint || !closestTerminal) break;

		addGreedyLForm(startTerminalA, startTerminalB, steinerPoint);

		startTerminalA = steinerPoint;
		startTerminalB = closestTerminal;

		unvisitedNodes_.erase(closestTerminal);
		currentbbAB = { *startTerminalA, *startTerminalB };
	}
	graph->steiner.push_back(new Edge{ new Node{startTerminalA->x, startTerminalB->y},startTerminalA });
	graph->steiner.push_back(new Edge{ new Node{startTerminalA->x, startTerminalB->y},startTerminalB });

};

/** @brief Перебирает подмножества Hanan-кандидатов и выбирает MST минимального веса.
 * @warning Количество подмножеств растёт экспоненциально с числом кандидатов.
 */
void algorithm::Hanan_grid_exact(Graph* graph)
{
	if (graph == nullptr || graph->nodes.size() < 2) {
		return;
	}

	std::vector<GridPoint> terminals;
	terminals.reserve(graph->nodes.size());
	std::set<int> xCoordinates;
	std::set<int> yCoordinates;
	for (const Node* node : graph->nodes) {
		const GridPoint terminal{ node->x, node->y };
		if (std::find(terminals.begin(), terminals.end(), terminal) == terminals.end()) {
			terminals.push_back(terminal);
		}
		xCoordinates.insert(node->x);
		yCoordinates.insert(node->y);
	}

	if (terminals.size() < 2) {
		return;
	}

	std::vector<GridPoint> candidates;
	for (const int x : xCoordinates) {
		for (const int y : yCoordinates) {
			const GridPoint point{ x, y };
			if (std::find(terminals.begin(), terminals.end(), point) == terminals.end()) {
				candidates.push_back(point);
			}
		}
	}

	std::vector<GridPoint> bestPoints = terminals;
	int bestLength = buildMst(bestPoints, nullptr);
	std::vector<GridPoint> selected;
	const size_t maximumSteinerPoints = terminals.size() - 2;

	auto enumerate = [&](auto&& self, size_t firstCandidate) -> void {
		std::vector<GridPoint> points = terminals;
		points.insert(points.end(), selected.begin(), selected.end());
		const int length = buildMst(points, nullptr);
		if (length < bestLength) {
			bestLength = length;
			bestPoints = std::move(points);
		}

		if (selected.size() == maximumSteinerPoints) {
			return;
		}

		for (size_t candidate = firstCandidate; candidate < candidates.size(); ++candidate) {
			selected.push_back(candidates[candidate]);
			self(self, candidate + 1);
			selected.pop_back();
		}
	};

	enumerate(enumerate, 0);

	std::vector<std::pair<size_t, size_t>> tree;
	buildMst(bestPoints, &tree);
	for (const auto& [from, to] : tree) {
		const GridPoint bend{ bestPoints[from].x, bestPoints[to].y };
		addLForm(graph, bestPoints[from], bestPoints[to], bend);
	}
}