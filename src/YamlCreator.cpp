#include "YamlCreator.h"
#include <boost/filesystem.hpp>
#include <fstream>
#include <iostream>
#include <algorithm>

namespace fs = boost::filesystem;

YamlCreator::YamlCreator() {
}

std::string YamlCreator::trim(const std::string& str) {
    size_t first = str.find_first_not_of(" \t\n\r");
    if (first == std::string::npos) return "";
    size_t last = str.find_last_not_of(" \t\n\r");
    return str.substr(first, last - first + 1);
}

std::vector<std::string> YamlCreator::readClassesFile(const std::string& filepath) {
    std::vector<std::string> classes;

    if (!fs::exists(filepath)) {
        std::cerr << "classes.txt file not found! Please create a classes.txt labelmap and move it to "
            << filepath << std::endl;
        return classes;
    }

    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Error opening file: " << filepath << std::endl;
        return classes;
    }

    std::string line;
    while (std::getline(file, line)) {
        std::string trimmed = trim(line);
        if (!trimmed.empty()) {
            classes.push_back(trimmed);
        }
    }

    file.close();
    return classes;
}

void YamlCreator::writeYamlFile(const std::string& filepath,
    const std::string& dataset_path,
    const std::string& train_path,
    const std::string& val_path,
    int num_classes,
    const std::vector<std::string>& classes) {
    std::ofstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Error creating YAML file: " << filepath << std::endl;
        return;
    }

    // Write YAML content
    file << "path: " << dataset_path << "\n";
    file << "train: " << train_path << "\n";
    file << "val: " << val_path << "\n";
    file << "nc: " << num_classes << "\n";
    file << "names:\n";

    for (const auto& class_name : classes) {
        file << "  - " << class_name << "\n";
    }

    file.close();
    std::cout << "Created config file at " << filepath << std::endl;
}

void YamlCreator::createDataYaml(const std::string& path_to_classes_txt,
    const std::string& path_to_data_yaml,
    const std::string& dataset_path,
    const std::string& train_path,
    const std::string& val_path) {
    // Read classes from classes.txt
    std::vector<std::string> classes = readClassesFile(path_to_classes_txt);

    if (classes.empty()) {
        return;
    }

    int number_of_classes = static_cast<int>(classes.size());

    // Write YAML file
    writeYamlFile(path_to_data_yaml, dataset_path, train_path, val_path,
        number_of_classes, classes);
}