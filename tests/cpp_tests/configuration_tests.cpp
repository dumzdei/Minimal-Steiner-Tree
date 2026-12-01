#include "core/Configuration.hpp"

#include <cassert>
#include <iostream>

int main() {
    const auto document = nlohmann::json::parse(R"({
        "design": {
            "grid_width": 100,
            "grid_height": 80,
            "grid_unit": 1,
            "layers": [{"id": "M1", "name": "Metal 1", "direction": "horizontal", "cost_multiplier": 1.5}],
            "via_cost": 2.0
        },
        "obstacles": [{"id": "O1", "layer": "M1", "x_start": 1, "y_start": 2, "x_end": 3, "y_end": 4}],
        "nets": [{"net_id": "N1", "weight": 2.5, "terminals": [{"id": "A", "layer": "M1", "x": 0, "y": 0}]}],
        "steiner_params": {
            "algorithm": "mst",
            "point_generation": "hanan",
            "routing_model": "rectilinear",
            "mst_method": "prim",
            "hanan_grid_enabled": true,
            "obstacle_aware": false,
            "multi_layer": false,
            "mst_baseline": true,
            "allow_diagonal": false,
            "preferred_direction_enforcement": false,
            "post_optimization": false,
            "improvement_iterations": 3,
            "max_steiner_points": 10,
            "convergence_tol": 0.01,
            "bend_penalty": 4.0,
            "min_improvement_percent": 5.0,
            "post_opt_methods": ["prune"]
        }
    })");

    const Library library = document.get<Library>();
    assert(library.design.layers[0].id == "M1");
    assert(library.obstacles[0].x_end == 3);
    assert(library.nets.size() == 1);
    assert(library.nets[0].terminals[0].id == "A");
    assert(library.steiner_params.mst_method == "prim");

    const nlohmann::json serialized = library;
    assert(serialized.at("nets").at(0).at("net_id") == "N1");
    assert(serialized.at("steiner_params").at("hanan_grid_enabled") == true);

    std::cout << "ConfigurationTests passed\n";
    return 0;
}
