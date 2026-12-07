#include "Process.hpp"
using json = nlohmann::json;

/** @file Process.cpp
 * @brief Реализация координации графов, алгоритмов и JSON-экспорта.
 */

/** @brief Создаёт полный граф и служебные индексы для каждой входной сети. */
void Process::createGraphsFromFile()
{
	for (const auto& net : lib.nets)
	{
		Graph* graph = new Graph(this, net);

		graphs.push_back(graph);
	}

	for (Graph* graph : graphs)
	{
		for (Edge* edge : graph->edges)
		{
			graph->adj[edge->from->id].push_back(edge);
			graph->adj[edge->to->id].push_back(edge);

		}
	}
	for (Graph* graph : graphs)
	{
		for (auto node : graph->nodes)
		{
			graph->parent[node->id] = node->id;
		}
	}

}

/** @brief Строит MST, Hanan-кандидаты и выбранное дерево для каждой сети. */
void Process::buildTreesForGraphs()
{
	for (auto& graph_ : graphs)
	{
		switch (mstType)
		{
		case MstBuldingType::kruskal:
			mst::Kruskal(graph_);
			break;
		case MstBuldingType::primma:
			mst::Primma(graph_);
			break;
		default:
			break;
		}
		
		//Create candidates:
		std::string d = "hanan";
		graph_->createCandidateNodesToSteiner(d);

		//Steiner Tree:
		switch (steinerType)
		{
		case SteinerTreeBuldingType::flute:
			algorithm::Flute(graph_);
			break;
		case SteinerTreeBuldingType::hanan_grid_exact:
			algorithm::Hanan_grid_exact(graph_);
			break;
		case SteinerTreeBuldingType::iterative_refinement:
			algorithm::Iterative_refinement(graph_);
			break;
		case SteinerTreeBuldingType::hanan_grid_greedy:
			algorithm::Hanan_grid_greedy(graph_);
			break;
		default:
			break;
		}

	}
}

/**
 * @brief Сериализует построенные рёбра Штейнера в выходной JSON.
 * @details Для каждой сети создаёт объект с `net_id` и массивом `edges`.
 * Каждое ребро представляется координатами его начальной и конечной точек;
 * записываются рёбра из `Graph::steiner`, а не из промежуточного MST.
 * @param out Открытый поток, в который записывается JSON-документ.
 */
void Process::writeGraphsToFile(std::ostream& out) {
	json root;
	root["nets"] = json::array();

	for (const auto& graph : graphs) {
		json net_json;
		net_json["net_id"] = graph->net_id;
		net_json["edges"] = json::array();

		for (const auto& edge : graph->steiner) {
			json edge_json;

			edge_json["from"] = {
			{ "x", edge->from->x },
			{ "y", edge->from->y }
			};

			edge_json["to"] = {
			{ "x", edge->to->x },
			{ "y", edge->to->y }
			};

			net_json["edges"].push_back(edge_json);
		}
		root["nets"].push_back(net_json);

	}

	out << root.dump(2) << std::endl;
};
/* ���������������� ��� (��� ������� ����� �����)
void Process::writeGraphsToFile(std::ostream& out) {
	json root;
	root["nets"] = json::array();

	auto edges_to_json = [](const std::vector<Edge*>& edge_list) {
		json arr = json::array();
		for (const auto& edge : edge_list) {
			if (!edge || !edge->from || !edge->to) continue;

			json edge_json;
			edge_json["from"] = {
				{ "x",  edge->from->x },
				{ "y",  edge->from->y },
				{ "sp", edge->from->steiner ? 1 : 0 }
			};

			edge_json["to"] = {
				{ "x",  edge->to->x },
				{ "y",  edge->to->y },
				{ "sp", edge->to->steiner ? 1 : 0 }
			};

			arr.push_back(edge_json);
		}
		return arr;
		};

	for (const auto& graph : graphs) {
		json net_json;
		net_json["net_id"] = graph->net_id;

		net_json["mst"] = {
			{ "edges", edges_to_json(graph->mst) }
		};

		net_json["steiner"] = {
			{ "edges", edges_to_json(graph->steiner) }
		};

		root["nets"].push_back(net_json);
	}

	out << root.dump(2) << std::endl;
};*/

/** @brief Проверяет пересечение охватывающего прямоугольника ребра с препятствием. */
bool Process::isEdgeCrossObstacles(const Edge* _edge)
{
	int minX = std::min(_edge->from->x, _edge->to->x);
	int maxX = std::max(_edge->from->x, _edge->to->x);
	int minY = std::min(_edge->from->y, _edge->to->y);
	int maxY = std::max(_edge->from->y, _edge->to->y);

	for (const auto& obs : lib.obstacles)
	{
		//if (obs.layer != _edge->from->layer || obs.layer != _edge->to->layer) continue;

		if (minX <= obs.x_end && maxX >= obs.x_start && minY <= obs.y_end && maxY >= obs.y_start)
		{
			return true;
		}
	}
	return false;
}
