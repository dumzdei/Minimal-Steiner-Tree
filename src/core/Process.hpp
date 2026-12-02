#include "Configuration.hpp"
#include "GraphStruct.hpp"
#include "mstAlgorithms.hpp"
#include "SteinerAlgorithms.hpp"

enum SteinerTreeBuldingType
{
	hanan_grid_greedy,
	hanan_grid_exact,
	iterative_refinement,
	flute
};
enum MstBuldingType
{
	kruskal,
	primma
};

class Process
{
public:
	Library					lib;
	std::vector<Graph*>		graphs;
	SteinerTreeBuldingType	steinerType = SteinerTreeBuldingType::hanan_grid_greedy;
	MstBuldingType			mstType		= MstBuldingType::kruskal;

public:
    Process(Library& lib_) : lib(lib_)
    {
        //MST
        if (lib.steiner_params.mst_method == "prim") {
            mstType = MstBuldingType::primma;
        }
        else if (lib.steiner_params.mst_method == "kruskal") {
            mstType = MstBuldingType::kruskal;
        }
        else {
            throw std::invalid_argument("Unknown MST method: " + lib.steiner_params.mst_method);
        }

        //Steiner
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
    ~Process() {for (Graph* graph : graphs){delete(graph);}};
public:
	void createGraphsFromFile(); //create graph and adding it to vector graphs
	void buildTreesForGraphs();  // make mst and steiner.
	bool isEdgeCrossObstacles(const Edge* _edge);
	
	void writeGraphsToFile(std::ostream& out);
};