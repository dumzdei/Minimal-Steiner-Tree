#pragma once

#include <string>
#include <vector>

#include "json.hpp"

/**
 * @file Configuration.hpp
 * @brief JSON-модели входного файла задачи.
 * @details Все структуры этого файла сериализуются библиотекой nlohmann::json.
 * Имена полей в JSON совпадают с именами членов структур.
 * @defgroup configuration Модели входной конфигурации
 * @brief Типы, описывающие технологию, сети и параметры алгоритма.
 * @{
 */

/** @brief Описание слоя трассировки. */
struct Layer {
    /** @brief Уникальный идентификатор слоя. */
    std::string id;
    /** @brief Отображаемое имя слоя. */
    std::string name;
    /** @brief Предпочтительное направление трассировки. */
    std::string direction;
    /** @brief Коэффициент стоимости сегмента на слое. */
    double cost_multiplier = 0;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Layer, id, name, direction, cost_multiplier)

/** @brief Геометрические и технологические параметры рабочей области. */
struct Design {
    /** @brief Ширина рабочей сетки. */
    int grid_width = 0;
    /** @brief Высота рабочей сетки. */
    int grid_height = 0;
    /** @brief Размер единицы сетки. */
    int grid_unit = 0;
    /** @brief Доступные слои трассировки. */
    std::vector<Layer> layers = {};
    /** @brief Стоимость перехода между слоями. */
    double via_cost = 0;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Design, grid_width, grid_height, grid_unit, layers, via_cost)

/** @brief Прямоугольное препятствие на слое трассировки. */
struct Obstacle {
    /** @brief Уникальный идентификатор препятствия. */
    std::string id;
    /** @brief Идентификатор слоя, к которому относится препятствие. */
    std::string layer;
    /** @brief Горизонтальная координата первой границы. */
    int x_start = 0;
    /** @brief Вертикальная координата первой границы. */
    int y_start = 0;
    /** @brief Горизонтальная координата второй границы. */
    int x_end = 0;
    /** @brief Вертикальная координата второй границы. */
    int y_end = 0;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Obstacle, id, layer, x_start, y_start, x_end, y_end)

/** @brief Терминальная точка сети. */
struct Terminal {
    /** @brief Уникальный идентификатор терминала в сети. */
    std::string id;
    /** @brief Слой расположения терминала. */
    std::string layer;
    /** @brief Горизонтальная координата терминала. */
    int x = 0;
    /** @brief Вертикальная координата терминала. */
    int y = 0;
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Terminal, id, layer, x, y)

/** @brief Набор терминалов, подлежащих соединению. */
struct Net {
    /** @brief Идентификатор сети. */
    std::string net_id;
    /** @brief Вес сети для последующей оптимизации. */
    double weight = 0;
    /** @brief Терминалы сети. */
    std::vector<Terminal> terminals = {};
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Net, net_id, weight, terminals)

/** @brief Параметры выбора и настройки алгоритма построения дерева. */
struct SteinerParams {
    /** @brief Имя алгоритма Штейнера: `hanan_grid_greedy`, `hanan_grid_exact`, `iterative_refinement` или `flute`. */
    std::string algorithm;
    /** @brief Стратегия генерации точек-кандидатов. */
    std::string point_generation;
    /** @brief Модель трассировки. */
    std::string routing_model;
    /** @brief Алгоритм MST: `kruskal` или `prim`. */
    std::string mst_method;
    /** @brief Признак включения Hanan-сетки. */
    bool hanan_grid_enabled = false;
    /** @brief Признак учёта препятствий. */
    bool obstacle_aware = false;
    /** @brief Признак многослойной трассировки. */
    bool multi_layer = false;
    /** @brief Признак использования MST как базового решения. */
    bool mst_baseline = false;
    /** @brief Разрешает диагональные соединения. */
    bool allow_diagonal = false;
    /** @brief Применяет предпочтительные направления слоёв. */
    bool preferred_direction_enforcement = false;
    /** @brief Включает постоптимизацию. */
    bool post_optimization = false;
    /** @brief Максимальное число итераций улучшения. */
    int improvement_iterations = 0;
    /** @brief Верхняя граница числа точек Штейнера. */
    int max_steiner_points = 0;
    /** @brief Допуск сходимости. */
    double convergence_tol = 0;
    /** @brief Штраф за изгиб. */
    double bend_penalty = 0;
    /** @brief Минимальное относительное улучшение результата. */
    double min_improvement_percent = 0;
    /** @brief Имена применяемых методов постоптимизации. */
    std::vector<std::string> post_opt_methods = {};
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(SteinerParams, algorithm, point_generation, routing_model,
    mst_method, hanan_grid_enabled, obstacle_aware, multi_layer, mst_baseline, allow_diagonal,
    preferred_direction_enforcement, post_optimization, improvement_iterations, max_steiner_points,
    convergence_tol, bend_penalty, min_improvement_percent, post_opt_methods)

/** @brief Корневой объект входного JSON-документа. */
struct Library {
    /** @brief Параметры рабочей области и слоёв. */
    Design design = {};
    /** @brief Запрещённые прямоугольные области. */
    std::vector<Obstacle> obstacles = {};
    /** @brief Сети для независимой обработки. */
    std::vector<Net> nets = {};
    /** @brief Параметры выбора алгоритмов. */
    SteinerParams steiner_params = {};
};
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(Library, design, obstacles, nets, steiner_params)

/** @} */
