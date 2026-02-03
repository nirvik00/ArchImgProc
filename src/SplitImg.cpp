#include "SplitImg.h"
#include <boost/filesystem.hpp>
#include <iostream>
#include <iomanip>
#include <sstream>

SplitImg::SplitImg(std::string& _a, std::string& _b, int t, int o) {
    SplitImg::inputPath = _a;
    SplitImg::outputPath = _b;
    SplitImg::tileSize = t;
    SplitImg::overlap = o;
}

int SplitImg::countFilesNonRecursive(const std::string& directory) {
    namespace fs = boost::filesystem;
    int count = 0;
    if (fs::exists(directory) && fs::is_directory(directory)) {
        for (const auto& entry : fs::directory_iterator(directory)) {
            if (fs::is_regular_file(entry.status())) {
                count++;
            }
        }
    }
    return count;
}

void SplitImg::splitImageWithOverlap() {
    namespace fs = boost::filesystem;
    fs::create_directories(outputPath);
    cv::Mat img = cv::imread(inputPath);
    if (img.empty()) {
        std::cerr << "Error: Could not read image from " << inputPath << std::endl;
        return;
    }
    int img_h = img.rows;
    int img_w = img.cols;
    int tile_id = countFilesNonRecursive(outputPath);
    int stride = tileSize - overlap;
    for (int y = 0; y < img_h; y += stride) {
        for (int x = 0; x < img_w; x += stride) {
            int x_end = std::min(x + tileSize, img_w);
            int y_end = std::min(y + tileSize, img_h);
            cv::Mat tile = img(cv::Range(y, y_end), cv::Range(x, x_end));
            int pad_x = tileSize - tile.cols;
            int pad_y = tileSize - tile.rows;
            if (pad_x > 0 || pad_y > 0) {
                cv::copyMakeBorder(tile, tile, 0, pad_y, 0, pad_x,
                    cv::BORDER_CONSTANT, cv::Scalar(0, 0, 0));
            }
            std::ostringstream filename;
            filename << "tile_" << std::setfill('0') << std::setw(4) << tile_id << ".png";
            std::string output_path = (fs::path(outputPath) / filename.str()).string();
            cv::imwrite(output_path, tile);
            tile_id++;
        }
    }
    std::cout << "Saved " << tile_id << " tiles to " << outputPath << std::endl;
}