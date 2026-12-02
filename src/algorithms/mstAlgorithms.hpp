/**
 * @file mstAlgorithms.hpp
 * @brief Содержит объявления функций всех алгоритмов для построения MST.
 */
#include "./GraphStruct.hpp"
#include <algorithm>
#include <unordered_set>
#include <queue>

namespace mst
{
	void Kruskal(Graph* graph_);
	void Primma(Graph* graph_);
};