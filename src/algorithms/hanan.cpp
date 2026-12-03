#include "hanan.hpp"
#include<set>

#include "./GraphStruct.hpp"
#include "SteinerAlgorithms.hpp"


void Graph::createCandidateNodesToSteiner(std::string& GenerateType)
{
	if (GenerateType == "hanan")
	{
		std::set<int> xSet = {};
		std::set<int> ySet = {};
		//createHanan;
		for (Node* node : this->nodes)
		{
			xSet.insert(node->x);
			ySet.insert(node->y);
		}
		std::vector<int> xValues(xSet.begin(), xSet.end());
		std::vector<int> yValues(ySet.begin(), ySet.end());
		for (const auto& x_ : xValues) {
			for (const auto& y_ : yValues) {
				bool have = false;
				Node* point = new Node( x_, y_ );
				for (Node* _node : this->nodes) {
					if (_node == point) {
						have = true;
						break;
					}
				}
				if (!have)
					this->CandidateNodesToSteiner.push_back(point);
			}
		}
		xSet.clear();
		ySet.clear();
		xValues.clear();
		yValues.clear();
	}
	else if (GenerateType == "hanan_extended")
	{//create hanan + 1/2 mst
		for (const Edge* _edge : this->mst)
		{
			Node* point = new Node( (_edge->from->x + _edge->to->x) / 2 , 
						(_edge->from->x + _edge->to->x) / 2);
			this->CandidateNodesToSteiner.push_back(point);
		}
	}
	else if (GenerateType == "grid_all")
	{
		//create all nodes:
	}
}
std::pair<Node*, Node*> findClosestNode(const BBbox& box_, std::set<Node*>& unvisitedSet) {
	if (unvisitedSet.empty()) return { nullptr, nullptr };

	Node* closestTerminal = nullptr;
	double minDist = 10000000;
	int MinIndex = 0;

	for (Node* node : unvisitedSet) {
		if (!node) continue;

		double arr[4] = {
			std::abs(box_.min.x - node->x) + std::abs(box_.min.y - node->y),
			std::abs(box_.min.x - node->x) + std::abs(box_.max.y - node->y),
			std::abs(box_.max.x - node->x) + std::abs(box_.min.y - node->y),
			std::abs(box_.max.x - node->x) + std::abs(box_.max.y - node->y)
		};

		double minVal = arr[0];
		int index = 0;

		for (int i = 1; i < 4; i++) {
			if (arr[i] < minVal) {
				minVal = arr[i];
				index = i;
			}
		}

		if (minVal < minDist) {
			minDist = minVal;
			closestTerminal = node;
			MinIndex = index;
		}
	}

	Node* steinerPoint = nullptr;
	switch (MinIndex) {
	case 0: steinerPoint = new Node(box_.min.x, box_.min.y); break;
	case 1: steinerPoint = new Node(box_.min.x, box_.max.y); break;
	case 2: steinerPoint = new Node(box_.max.x, box_.min.y); break;
	case 3: steinerPoint = new Node(box_.max.x, box_.max.y); break;
	}

	return { steinerPoint, closestTerminal };
}



void algorithm::Hanan_grid_greedy(Graph* graph) {

	Node* startTerminalA = graph->mst[0]->from;
	Node* startTerminalB = graph->mst[0]->to;
	BBbox currentbbAB = { *startTerminalA, *startTerminalB };

	std::set<Node*> unvisitedNodes_(graph->nodes.begin(), graph->nodes.end());
	unvisitedNodes_.erase(startTerminalA);
	unvisitedNodes_.erase(startTerminalB);

	auto addLForm = [&](Node* termA, Node* termB, Node* steiner) {

		bool isSameAsA = termA == steiner;
		bool isSameAsB = termB == steiner;

		Node bend = (isSameAsA || isSameAsB) ? Node{ termA->x, termB->y } : Node{ steiner->x, steiner->y };

		if (termA->x != bend.x || termA->y != bend.y) {
			graph->steiner.push_back(new Edge{ new Node{termA->x, termA->y}, new Node{bend.x, bend.y} });
		}
		if (termB->x != bend.x || termB->y != bend.y) {
			graph->steiner.push_back(new Edge{ new Node{termB->x, termB->y}, new Node{bend.x, bend.y} });
		}
		};

	while (!unvisitedNodes_.empty()) {
		auto [steinerPoint, closestTerminal] = findClosestNode(currentbbAB, unvisitedNodes_);
		if (!steinerPoint || !closestTerminal) break;

		addLForm(startTerminalA, startTerminalB, steinerPoint);

		startTerminalA = steinerPoint;
		startTerminalB = closestTerminal;

		unvisitedNodes_.erase(closestTerminal);
		currentbbAB = { *startTerminalA, *startTerminalB };
	}
	graph->steiner.push_back(new Edge{ new Node{startTerminalA->x, startTerminalB->y},startTerminalA });
	graph->steiner.push_back(new Edge{ new Node{startTerminalA->x, startTerminalB->y},startTerminalB });

};

void algorithm::Hanan_grid_exact(Graph* graph_)
{
	//ƒ»Ã¿
}
;


