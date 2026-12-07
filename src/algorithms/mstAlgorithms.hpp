#pragma once

#include "./GraphStruct.hpp"
#include <algorithm>
#include <queue>
#include <unordered_set>

/**
 * @file mstAlgorithms.hpp
 * @brief Интерфейсы алгоритмов минимального остовного дерева.
 * @defgroup mst Алгоритмы MST
 * @brief Построение минимального остова полного графа сети.
 * @{
 */

namespace mst
{
    /**
     * @brief Строит MST алгоритмом Краскала с системой непересекающихся множеств.
     * @param graph_ Граф сети.
     * @pre Граф содержит рёбра в @ref Graph::edges.
     * @post Заполняет @ref Graph::mst невладеющими указателями на выбранные рёбра.
     */
    void Kruskal(Graph* graph_);
    /**
     * @brief Строит MST алгоритмом Прима.
     * @param graph_ Граф сети.
     * @pre Граф содержит хотя бы одну вершину.
     * @post Заполняет @ref Graph::mst невладеющими указателями на выбранные рёбра.
     */
    void Primma(Graph* graph_);
};

/** @} */
