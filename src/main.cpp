#include "Configuration.hpp"
#include "GraphStruct.hpp"
#include <iostream>
#include <fstream>
#include <execution> 
#include "./mstAlgorithms.hpp"
#include "./SteinerAlgorithms.hpp"


int main(int argc, char* argv[])
{
    if (argc != 3) {
        std::cerr << "Usage: SteinerTree <input_json> <output_json>" << std::endl;
        return 1;
    }

    Process* work = new Process;

    std::string input_path = argv[1];
    std::string output_path = argv[2];
    std::ofstream out(output_path);
    try {
        std::ifstream in(input_path);
        if (!in.is_open()) {
            return 1;
        }
        nlohmann::json j = nlohmann::json::parse(in);
        Library lib = j.get<Library>();
        std::cout << "Data from " << input_path << " successfully loaded" << std::endl;
        work->lib = lib;
        std::cout << "Data from " << input_path << "successfully loaded" << std::endl;
    }
    catch (const nlohmann::json::exception& e) {
        std::cerr << "Failed to parse JSON (ID: " << e.id << "): " << e.what() << std::endl;
        return 1;
    }

    work->parseGraphs();

    if (work->lib.steiner_params.mst_method == "prim")
    {
        for (Graph* graph : work->graphs)
            Primma(graph);
    }
    else {
        for (Graph* graph : work->graphs)
            Kruskal(graph);
    }
    //std::for_each(std::execution::par, work->graphs.begin(), work->graphs.end(), []() {});

   if(work->lib.steiner_params.hanan_grid_enabled == true)
       for (Graph* graph : work->graphs)
           graph->createCandidateNodesToSteiner(work->lib.steiner_params.point_generation);

    if (work->lib.steiner_params.algorithm == "hanan_grid_greedy")
        for (Graph* graph : work->graphs)
           
 
    if (!out.is_open()) {
        return 1;
    }
    work->writeGraphsToFile(out);
    delete work;
    return 0;
}