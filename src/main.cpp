#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>
#include <iostream>
#include <fstream>
#include <vector>
#include <chrono>
#include <string>
#include <boost/filesystem.hpp>

#include "ProcessImage.h"
#include "SplitImg.h";
#include "DatasetSplitter.h"
#include "YamlCreator.h"
#include "YoloTiledDetector.h"


void SplitImage() {
   std::string a = "C:/Users/nsdev/source/repos/opencv002/input_images/p003.png";
   std::string b = "C:/Users/nsdev/source/repos/opencv002/dataset";
   int t = 512;
   int o = 100;
   SplitImg splitter(a, b, t, o);
   splitter.splitImageWithOverlap();
}

void SplitDataset() {
    std::string a2 = "door_dataset/images";
    std::string b2 = "door_dataset/labels";
    std::string c2 = "door_dataset_training";
    DatasetSplitter ds;
    ds.splitDataset(a2, b2, c2);
}

void printFileContents(const std::string& filepath) {
    std::ifstream file(filepath);
    if (!file.is_open()) {
        std::cerr << "Could not open file: " << filepath << std::endl;
        return;
    }
    std::cout << "\nFile contents:\n\n";
    std::string line;
    while (std::getline(file, line)) {
        std::cout << line << std::endl;
    }
    file.close();
}

void ConstructYaml() {
    std::string path_to_classes_txt = "door_dataset/classes.txt";
    std::string path_to_data_yaml = "door_dataset_training/data.yaml";
    YamlCreator creator;
    creator.createDataYaml(path_to_classes_txt, path_to_data_yaml);
    printFileContents(path_to_data_yaml);
}

void RunModel() {
    namespace fs = boost::filesystem;

    // Single image configuration
    std::string model_path = "C:/Users/nsdev/source/repos/opencv003/data/models/best.onnx";
    std::string input_image = "C:/Users/nsdev/source/repos/opencv003/input_images/tk02.png";  // Single image path
    std::string output_dir = "output";
    int tile_size = 512;
    float conf = 0.1f;

    // Create output directory
    fs::create_directories(output_dir);

    // Check if input image exists
    if (!fs::exists(input_image)) {
        std::cerr << "Error: Input image not found: " << input_image << std::endl;
        return;
    }

    // Initialize detector
    std::cout << "Loading model: " << model_path << std::endl;
    YoloTiledDetector detector(model_path, conf);

    // Get filename from path
    fs::path input_path(input_image);
    std::string filename = input_path.filename().string();
    std::string output_path = (fs::path(output_dir) / ("out_" + filename)).string();

    // Process the single image
    std::cout << "\n=== Processing: " << filename << " ===" << std::endl;
    detector.stitchYoloResults(input_image, output_path, tile_size);

    std::cout << "\nProcessing complete!" << std::endl;
    std::cout << "Output saved to: " << output_path << std::endl;
}

void test() {
    std::string image_path = "C:/Users/nsdev/source/repos/opencv002/test_rect.png";
    cv::Mat img = cv::imread(image_path);
    ProcessImage pi(img);
    pi.test();
}

int main() {
    // test();    
    // SplitImage();
    // SplitDataset();
    // ConstructYaml();
    RunModel();
    return 0;
}




