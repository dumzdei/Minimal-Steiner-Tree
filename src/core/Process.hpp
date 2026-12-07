#pragma once

#include "Configuration.hpp"
#include "GraphStruct.hpp"
#include "mstAlgorithms.hpp"
#include "SteinerAlgorithms.hpp"

/**
 * @file Process.hpp
 * @brief Координация построения деревьев для всех сетей конфигурации.
 * @defgroup processing Конвейер обработки
 * @brief Создание графов, выбор алгоритмов и сериализация результата.
 * @{
 */

/** @brief Доступные стратегии построения дерева Штейнера. */
enum SteinerTreeBuldingType
{
    /** @brief Жадное построение по Hanan-сетке. */
    hanan_grid_greedy,
    /** @brief Полный перебор точек Hanan-сетки. */
    hanan_grid_exact,
    /** @brief Итеративное добавление улучшающих точек Штейнера. */
    iterative_refinement,
    /** @brief Зарезервированная стратегия FLUTE. */
    flute
};

/** @brief Поддерживаемые алгоритмы минимального остовного дерева. */
enum MstBuldingType
{
    /** @brief Алгоритм Краскала. */
    kruskal,
    /** @brief Алгоритм Прима. */
    primma
};

/**
 * @brief Управляет графами всех сетей и последовательностью их обработки.
 * @details Объект владеет элементами @ref graphs. Каждый граф создаётся из одной
 * записи @ref Net, затем для него строится MST и выбранное дерево Штейнера.
 */
class Process
{
public:
    /** @brief Десериализованная входная конфигурация. */
    Library lib;
    /** @brief Графы сетей; владеющие указатели удаляются деструктором. */
    std::vector<Graph*> graphs;
    /** @brief Выбранная стратегия дерева Штейнера. */
    SteinerTreeBuldingType steinerType = SteinerTreeBuldingType::hanan_grid_greedy;
    /** @brief Выбранный алгоритм построения MST. */
    MstBuldingType mstType = MstBuldingType::kruskal;

    /**
     * @brief Копирует конфигурацию и выбирает реализации алгоритмов по её строковым параметрам.
     * @param lib_ Исходная конфигурация из входного JSON.
     */
    Process(Library& lib_) : lib(lib_)
    {
        if (lib.steiner_params.mst_method == "prim") {
            mstType = MstBuldingType::primma;
        }
        else if (lib.steiner_params.mst_method == "kruskal") {
            mstType = MstBuldingType::kruskal;
        }

        const std::string& algo = lib.steiner_params.algorithm;
        if (algo == "hanan_grid_greedy") {
            steinerType = SteinerTreeBuldingType::hanan_grid_greedy;
        }
        else if (algo == "hanan_grid_exact") {
            steinerType = SteinerTreeBuldingType::hanan_grid_exact;
        }
        else if (algo == "iterative_refinement") {
            steinerType = SteinerTreeBuldingType::iterative_refinement;
        }
        else if (algo == "flute") {
            steinerType = SteinerTreeBuldingType::flute;
        }
    };

    /** @brief Удаляет все графы, которыми владеет @ref graphs. */
    ~Process() { for (Graph* graph : graphs) { delete(graph); } };

    /** @brief Создаёт по одному @ref Graph для каждой сети в @ref lib. */
    void createGraphsFromFile();

    /** @brief Строит MST и дерево Штейнера для каждого созданного графа. */
    void buildTreesForGraphs();

    /**
     * @brief Проверяет пересечение прямоугольника ребра с препятствиями.
     * @param _edge Проверяемое ребро.
     * @return `true`, если ограничивающий прямоугольник пересекает препятствие.
     */
    bool isEdgeCrossObstacles(const Edge* _edge);

    /**
     * @brief Записывает рассчитанные рёбра в выходной JSON.
     * @param out Открытый поток назначения.
     * @post Поток получает объект с массивом `nets` и массивами `edges`.
     */
    void writeGraphsToFile(std::ostream& out);
};

/** @} */
