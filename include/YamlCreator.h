#pragma once
#include <string>
#include <vector>

class YamlCreator
{
public:
    YamlCreator();

    void createDataYaml(const std::string& path_to_classes_txt,
        const std::string& path_to_data_yaml,
        const std::string& dataset_path = "door_dataset",
        const std::string& train_path = "images/train",
        const std::string& val_path = "images/val");

private:
    std::vector<std::string> readClassesFile(const std::string& filepath);
    void writeYamlFile(const std::string& filepath,
        const std::string& dataset_path,
        const std::string& train_path,
        const std::string& val_path,
        int num_classes,
        const std::vector<std::string>& classes);
    std::string trim(const std::string& str);
};