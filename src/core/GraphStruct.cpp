#include <json.hpp>
#include <GraphStruct.hpp>
using json = nlohmann::json;

/** @file GraphStruct.cpp
 * @brief Реализация владения узлами, рёбрами и полным графом сети.
 */

/** @brief Создаёт терминальный узел по явным координатам. */
Node::Node(int x, int y) {
	this->x = x;
	this->y = y;
}

Node::~Node() 
{

}

Edge::~Edge() 
{

}

/** @brief Создаёт полный граф сети на основе её терминалов. */
Graph::Graph(Process* work, const Net& net) {
	this->net_id = net.net_id;
	for (int i = 0; i < net.terminals.size(); i++)
	{
		const auto& term1 = net.terminals[i];
		Node* node = new Node(term1);
		this->nodes.push_back(node);

	}

	for (size_t from = 0; from < this->nodes.size(); from++)
	{
		unsigned to = from;

		while (to != this->nodes.size())
		{
			Edge* edge = new Edge(this->nodes[from], this->nodes[to]);
			/*if (work->isEdgeCrossObstacles(edge)) 
				delete edge;
			else*/
				this->edges.push_back(edge);
			
			to++;
		}
	}
}

/** @brief Освобождает принадлежащие графу рёбра, узлы и непринятых кандидатов. */
Graph::~Graph() {
	for (Edge* edge : this->edges) 
	{
		delete edge;
	}
	for (Node* node : this->nodes)
	{
		delete node;
	}
	for (Node* node : this->CandidateNodesToSteiner) 
	{
		delete node;
	}
	/*for (Edge* edge : this->steiner) {
		delete edge;
	}*/
}

/** @brief Создаёт ребро и вычисляет его манхэттенскую длину. */
Edge::Edge(Node* from, Node* to) {
	this->from = from;
	this->to = to;
	if (from == to) this->distance = 0;
	else this->distance = std::abs(from->x - to->x) + std::abs(from->y - to->y);
}

Node::Node(const Terminal& term) {
	this->x = term.x;
	this->y = term.y;
	this->layer = term.layer;
	this->id = term.id;
}