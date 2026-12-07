#include "Process.hpp"
using json = nlohmann::ordered_json;

/** @file Process.cpp
 * @brief Р РµР°Р»РёР·Р°С†РёСЏ РєРѕРѕСЂРґРёРЅР°С†РёРё РіСЂР°С„РѕРІ, Р°Р»РіРѕСЂРёС‚РјРѕРІ Рё JSON-СЌРєСЃРїРѕСЂС‚Р°.
 */

/** @brief РЎРѕР·РґР°С‘С‚ РїРѕР»РЅС‹Р№ РіСЂР°С„ Рё СЃР»СѓР¶РµР±РЅС‹Рµ РёРЅРґРµРєСЃС‹ РґР»СЏ РєР°Р¶РґРѕР№ РІС…РѕРґРЅРѕР№ СЃРµС‚Рё. */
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

/** @brief РЎС‚СЂРѕРёС‚ MST, Hanan-РєР°РЅРґРёРґР°С‚С‹ Рё РІС‹Р±СЂР°РЅРЅРѕРµ РґРµСЂРµРІРѕ РґР»СЏ РєР°Р¶РґРѕР№ СЃРµС‚Рё. */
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
 * @brief РЎРµСЂРёР°Р»РёР·СѓРµС‚ РїРѕСЃС‚СЂРѕРµРЅРЅС‹Рµ СЂС‘Р±СЂР° РЁС‚РµР№РЅРµСЂР° РІ РІС‹С…РѕРґРЅРѕР№ JSON.
 * @details Р”Р»СЏ РєР°Р¶РґРѕР№ СЃРµС‚Рё СЃРѕР·РґР°С‘С‚ РѕР±СЉРµРєС‚ СЃ `net_id` Рё РјР°СЃСЃРёРІРѕРј `edges`.
 * РљР°Р¶РґРѕРµ СЂРµР±СЂРѕ РїСЂРµРґСЃС‚Р°РІР»СЏРµС‚СЃСЏ РєРѕРѕСЂРґРёРЅР°С‚Р°РјРё РµРіРѕ РЅР°С‡Р°Р»СЊРЅРѕР№ Рё РєРѕРЅРµС‡РЅРѕР№ С‚РѕС‡РµРє;
 * Р·Р°РїРёСЃС‹РІР°СЋС‚СЃСЏ СЂС‘Р±СЂР° РёР· `Graph::steiner`, Р° РЅРµ РёР· РїСЂРѕРјРµР¶СѓС‚РѕС‡РЅРѕРіРѕ MST.
 * @param out РћС‚РєСЂС‹С‚С‹Р№ РїРѕС‚РѕРє, РІ РєРѕС‚РѕСЂС‹Р№ Р·Р°РїРёСЃС‹РІР°РµС‚СЃСЏ JSON-РґРѕРєСѓРјРµРЅС‚.
 */
//void Process::writeGraphsToFile(std::ostream& out) {
//	json root;
//	root["nets"] = json::array();
//
//	for (const auto& graph : graphs) {
//		json net_json;
//		net_json["net_id"] = graph->net_id;
//		net_json["edges"] = json::array();
//
//		for (const auto& edge : graph->steiner) {
//			json edge_json;
//
//			edge_json["from"] = {
//			{ "x", edge->from->x },
//			{ "y", edge->from->y }
//			};
//
//			edge_json["to"] = {
//			{ "x", edge->to->x },
//			{ "y", edge->to->y }
//			};
//
//			net_json["edges"].push_back(edge_json);
//		}
//		root["nets"].push_back(net_json);
//
//	}
//
//	out << root.dump(2) << std::endl;
//};

void Process::writeGraphsToFile(std::ostream& out) {
	json root;
	root["design"] = lib.design;
	root["obstacles"] = lib.obstacles;
	root["nets"] = json::array();

	const std::string default_layer = lib.design.layers.empty() ? "L1" : lib.design.layers.front().id;

	for (size_t i = 0; i < graphs.size(); ++i) {
		const auto& graph = graphs[i];
		if (!graph) continue;

		const Net* src_net = nullptr;
		if (i < lib.nets.size() && lib.nets[i].net_id == graph->net_id) {
			src_net = &lib.nets[i];
		}
		else {
			for (const auto& net : lib.nets) {
				if (net.net_id == graph->net_id) {
					src_net = &net;
					break;
				}
			}
		}

		double weight = src_net ? src_net->weight : (graph->weight > 0.0 ? graph->weight : 1.0);

		auto build_tree_json = [&](const std::vector<Edge*>& edge_list, bool is_steiner) {
			json edges_arr = json::array();
			json vias_arr = json::array();
			std::set<std::tuple<int, int, std::string, std::string>> unique_vias;
			double raw_cost = 0.0;

			auto add_via = [&](int vx, int vy, const std::string& l1, const std::string& l2) {
				if (l1 != l2 && unique_vias.insert({ vx, vy, l1, l2 }).second) {
					vias_arr.push_back({
						{ "x", vx },
						{ "y", vy },
						{ "from_layer", l1 },
						{ "to_layer", l2 }
						});
					raw_cost += lib.design.via_cost;
				}
				};

			auto is_terminal_point = [&](int x, int y) {
				if (!src_net) return false;
				for (const auto& t : src_net->terminals) {
					if (t.x == x && t.y == y) return true;
				}
				return false;
				};

			for (const auto& edge : edge_list) {
				if (!edge || !edge->from || !edge->to) continue;

				std::string from_layer = edge->from->layer.empty() ? default_layer : edge->from->layer;
				std::string to_layer = edge->to->layer.empty() ? from_layer : edge->to->layer;

				// Если узел не совпадает с терминалом, помечаем его как точку Штейнера
				int from_sp = (edge->from->steiner || (is_steiner && !is_terminal_point(edge->from->x, edge->from->y))) ? 1 : 0;
				int to_sp = (edge->to->steiner || (is_steiner && !is_terminal_point(edge->to->x, edge->to->y))) ? 1 : 0;

				json edge_json;
				edge_json["from"] = {
					{ "x", edge->from->x },
					{ "y", edge->from->y },
					{ "layer", from_layer },
					{ "sp", from_sp }
				};
				edge_json["to"] = {
					{ "x", edge->to->x },
					{ "y", edge->to->y },
					{ "layer", to_layer },
					{ "sp", to_sp }
				};
				edges_arr.push_back(edge_json);

				raw_cost += static_cast<double>(edge->distance);
				add_via(edge->to->x, edge->to->y, from_layer, to_layer);

				// Проверяем, не лежит ли терминал в этой точке на другом слое
				if (src_net) {
					for (const auto& t : src_net->terminals) {
						if (t.x == edge->from->x && t.y == edge->from->y && t.layer != from_layer) {
							add_via(t.x, t.y, from_layer, t.layer);
						}
						if (t.x == edge->to->x && t.y == edge->to->y && t.layer != to_layer) {
							add_via(t.x, t.y, to_layer, t.layer);
						}
					}
				}
			}

			double weight_factor = (weight > 0.0) ? weight : 1.0;
			double total_cost = std::round(raw_cost * weight_factor * 10000.0) / 10000.0;

			return json{
				{ "total_cost", total_cost },
				{ "edges", edges_arr },
				{ "vias", vias_arr }
			};
			};

		json net_json;
		net_json["net_id"] = graph->net_id;
		net_json["weight"] = weight;
		net_json["terminals"] = src_net ? json(src_net->terminals) : json::array();
		net_json["mst"] = build_tree_json(graph->mst, false);
		net_json["steiner"] = build_tree_json(graph->steiner, true);

		root["nets"].push_back(net_json);
	}

	out << root.dump(2) << std::endl;
};



/** @brief РџСЂРѕРІРµСЂСЏРµС‚ РїРµСЂРµСЃРµС‡РµРЅРёРµ РѕС…РІР°С‚С‹РІР°СЋС‰РµРіРѕ РїСЂСЏРјРѕСѓРіРѕР»СЊРЅРёРєР° СЂРµР±СЂР° СЃ РїСЂРµРїСЏС‚СЃС‚РІРёРµРј. */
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
};
