/**
 * @file SteinerAlgorithms.hpp
 * @brief Содержит объявления функций всех алгоритмов для построения дерева Штейнера.
 */
#include "./GraphStruct.hpp"
#include <map>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <algorithm>

namespace algorithm
{
	void Flute(Graph* graph_);
	void Hanan_grid_greedy(Graph* graph_);
	void Hanan_grid_exact(Graph* graph_);
	void Iterative_refinement(Graph* graph_);
};

class SteinerAlgorithm
{
public:
	Graph* workGraph = nullptr;
};