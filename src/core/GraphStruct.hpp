#pragma once

#include "Configuration.hpp"
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

/**
 * @file GraphStruct.hpp
 * @brief Структуры графа, используемые алгоритмами MST и Штейнера.
 * @defgroup graph Графовая модель
 * @brief Вершины, рёбра, геометрические помощники и граф сети.
 * @{
 */

class Process;

/** @brief Вершина графа: терминал или добавленная точка Штейнера. */
struct Node
{
    /** @brief Горизонтальная координата. */
    int x = 0;
    /** @brief Вертикальная координата. */
    int y = 0;
    /** @brief Идентификатор слоя исходного терминала. */
    std::string layer;
    /** @brief Уникальный идентификатор вершины. */
    std::string id;
    /** @brief `true`, если вершина добавлена как точка Штейнера. */
    bool steiner = false;

    /**
     * @brief Сравнивает координаты двух вершин.
     * @param other Вершина для сравнения.
     * @return `true`, когда координаты совпадают; слой и идентификатор не учитываются.
     */
    bool operator==(Node& other) {
        return x == other.x && y == other.y;
    }

    /** @brief Создаёт вершину из терминала входной конфигурации. */
    Node(const Terminal& term);
    /** @brief Создаёт точку Штейнера по координатам. */
    Node() = default;
    /** @param x Горизонтальная координата. @param y Вертикальная координата. */
    Node(int x, int y);
    /** @brief Уничтожает вершину; связанные рёбра не удаляет. */
    ~Node();
};

/** @brief Ненаправленное ребро с манхэттенской длиной. */
struct Edge
{
    /** @brief Начальная вершина; владение остаётся у графа или алгоритма. */
    Node* from;
    /** @brief Конечная вершина; владение остаётся у графа или алгоритма. */
    Node* to;
    /** @brief Манхэттенское расстояние между @ref from и @ref to. */
    int distance = 0;

    /** @brief Сравнивает рёбра по длине. */
    bool operator>(const Edge& other) { return distance > other.distance; }
    /** @brief Создаёт ребро и вычисляет манхэттенскую длину. */
    Edge(Node* from, Node* to);
    /** @brief Уничтожает только объект ребра, не его вершины. */
    ~Edge();
};

/**
 * @brief Осевой ограничивающий прямоугольник двух точек.
 * @details Используется при проверке препятствий и поиске ближайших точек.
 */
struct BBbox {
    /** @brief Левая нижняя граница прямоугольника. */
    Node min{ 0, 0 };
    /** @brief Правая верхняя граница прямоугольника. */
    Node max{ 0, 0 };

    BBbox() = default;
    /** @brief Строит минимальный ограничивающий прямоугольник пары точек. */
    BBbox(const Node& from_, const Node& to_) {
        min.x = std::min(from_.x, to_.x);
        min.y = std::min(from_.y, to_.y);
        max.x = std::max(from_.x, to_.x);
        max.y = std::max(from_.y, to_.y);
    };
    /** @brief Возвращает манхэттенское расстояние от точки до прямоугольника. */
    double distanceTo(const Node& p) const {
        double dx = std::max({ min.x - p.x, p.x - max.x });
        double dy = std::max({ min.y - p.y, p.y - max.y });
        return dx + dy;
    };
    /**
     * @brief Создаёт ближайшую к точке точку прямоугольника.
     * @warning Возвращает выделенный через `new` объект; вызывающий код владеет им.
     */
    Node* closestPoint(const Node& p) const {
        Node* res = new Node;
        res->x = std::clamp(p.x, min.x, max.x);
        res->y = std::clamp(p.y, min.y, max.y);
        return res;
    }
};

/**
 * @brief Полный рабочий граф одной сети.
 * @details @ref nodes владеет терминальными и принятыми точками Штейнера,
 * @ref edges владеет рёбрами полного графа. Векторы @ref mst и @ref steiner
 * обычно хранят не владеющие ссылки на рёбра из @ref edges. Кандидаты в
 * @ref CandidateNodesToSteiner принадлежат графу до переноса в @ref nodes.
 */
class Graph
{
public:
    /** @brief Идентификатор обрабатываемой сети. */
    std::string net_id;
    /** @brief Владеющие указатели на терминалы и активные точки Штейнера. */
    std::vector<Node*> nodes = {};
    /** @brief Владеющие указатели на рёбра полного графа. */
    std::vector<Edge*> edges = {};
    /** @brief Невладеющие ссылки на рёбра минимального остова. */
    std::vector<Edge*> mst = {};
    /** @brief Невладеющие ссылки на рёбра итогового дерева в обычных путях. */
    std::vector<Edge*> steiner = {};
    /** @brief Вес сети из входной конфигурации. */
    double weight = {};
    /** @brief Владеющие указатели на ещё не принятые точки-кандидаты. */
    std::vector<Node*> CandidateNodesToSteiner;
    /** @brief Списки смежности, индексированные строковым идентификатором вершины. */
    std::unordered_map<std::string, std::vector<Edge*>> adj;
    /** @brief Родители DSU, используемого алгоритмом Краскала. */
    std::unordered_map<std::string, std::string> parent;

    /** @brief Строит полный граф для терминалов сети. */
    Graph(Process* work, const Net& net);
    /** @brief Освобождает объекты, которыми владеют контейнеры графа. */
    ~Graph();
    /** @brief Находит представителя множества DSU с путевым сжатием. */
    std::string& find_set(std::string& i);
    /** @brief Объединяет два множества DSU. */
    void union_set(std::string u, std::string v);
    /**
     * @brief Генерирует точки-кандидаты заданной стратегии.
     * @param GenerateType Идентификатор стратегии из конфигурации.
     */
    void createCandidateNodesToSteiner(std::string& GenerateType);
};

/** @} */

