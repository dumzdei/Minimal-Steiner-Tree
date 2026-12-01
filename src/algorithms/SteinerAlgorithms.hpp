/**
 * @file SteinerAlgorithms.hpp
 * @brief Содержит объявления функций всех алгоритмов для построения дерева Штейнера.
 */
#include "./GraphStruct.hpp"

namespace algorithm
{
	void hanan_grid_greedy(Graph* graph_);
	void hanan_grid_exact(Graph* graph_);
	void iterative_refinement(Graph* graph_);
}