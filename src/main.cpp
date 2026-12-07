#include "Process.hpp"
#include <execution>
#include <fstream>
#include <iostream>

/**
 * @file main.cpp
 * @brief Консольная точка входа вычислительного ядра.
 * @details Принимает аргументы `<input_json> <output_json>`, строит маршруты
 * для всех сетей входной конфигурации и записывает их в выходной JSON.
 */

/**
 * @brief Запускает конвейер чтения конфигурации, построения и сериализации.
 * @param argc Число аргументов командной строки.
 * @param argv Аргументы; требуются путь к входному и выходному JSON.
 * @return `0` при успехе, `1` при ошибке аргументов, файла или JSON.
 */
int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: SteinerTree <input_json> <output_json>" << std::endl;
        return 1;
    }

    Library lib = {};
    std::string input_path = argv[1];
    std::string output_path = argv[2];
    std::ofstream out(output_path);
    try {
        std::ifstream in(input_path);
        if (!in.is_open()) {
            return 1;
        }
        nlohmann::json j = nlohmann::json::parse(in);
        lib = j.get<Library>();
        std::cout << "Data from " << input_path << " successfully loaded" << std::endl;
    }
    catch (const nlohmann::json::exception& e) {
        std::cerr << "Failed to parse JSON (ID: " << e.id << "): " << e.what() << std::endl;
        return 1;
    }

    Process* work = new Process(lib);

    work->createGraphsFromFile();
    work->buildTreesForGraphs();
 
    if (!out.is_open()) {
        return 1;
    }
    work->writeGraphsToFile(out);
    delete work;
    return 0;
}