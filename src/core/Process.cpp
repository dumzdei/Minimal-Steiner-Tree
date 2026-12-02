#include "Process.hpp"
using json = nlohmann::json;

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

void Process::buildTreesForGraphs()
{
	for (auto& graph_ : this->graphs)
	{
		switch (this->mstType)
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
		switch (this->steinerType)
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
		default:
			break;
		}

	}
}

void Process::writeGraphsToFile(std::ostream& out) {
	json root;
	root["nets"] = json::array();

	for (const auto& graph : graphs) {
		json net_json;
		net_json["net_id"] = graph->net_id;
		net_json["edges"] = json::array();

		for (const auto& edge : graph->mst) {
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
}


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
