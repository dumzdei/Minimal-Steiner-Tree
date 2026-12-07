#pragma once

#include "./GraphStruct.hpp"
#include <algorithm>
#include <map>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <vector>

/**
 * @file SteinerAlgorithms.hpp
 * @brief Интерфейсы алгоритмов построения дерева Штейнера.
 * @defgroup steiner Алгоритмы Штейнера
 * @brief Стратегии улучшения минимального остовного дерева.
 * @{
 */

namespace algorithm
{
    /**
     * @brief Зарезервированная точка расширения для алгоритма FLUTE.
     * @warning Текущая реализация не строит дерево и не изменяет граф.
     */
    void Flute(Graph* graph_);
    /**
     * @brief Жадно добавляет точки Hanan-сетки, сокращающие длину MST.
     * @param graph_ Граф сети, который будет изменён.
     * @post Обновляет @ref Graph::steiner.
     */
    void Hanan_grid_greedy(Graph* graph_);
    /**
     * @brief Перебирает подмножества Hanan-точек для поиска короткого дерева.
     * @param graph_ Граф сети, который будет изменён.
     * @warning Время работы экспоненциально от числа Hanan-кандидатов.
     */
    void Hanan_grid_exact(Graph* graph_);
    /**
     * @brief Итеративно выбирает кандидата с наибольшим улучшением MST.
     * @param graph_ Граф сети, который будет изменён.
     * @post Может пополнить @ref Graph::nodes и обновляет @ref Graph::steiner.
     */
    void Iterative_refinement(Graph* graph_);
};

/** @brief Базовый контейнер для реализации алгоритма, работающей с одним графом. */
class SteinerAlgorithm
{
public:
    /** @brief Не владеющий указатель на обрабатываемый граф. */
    Graph* workGraph = nullptr;
};

/** @} */
