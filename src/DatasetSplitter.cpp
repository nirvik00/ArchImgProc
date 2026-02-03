#include "DatasetSplitter.h"
#include <boost/filesystem.hpp>
#include <algorithm>
#include <random>
#include <iostream>

namespace fs = boost::filesystem;

DatasetSplitter::DatasetSplitter() {
}

void DatasetSplitter::createDirectories(const std::string& dst_base) {
    std::vector<std::string> splits = { "train", "val" };

    for (const auto& split : splits) {
        fs::create_directories(dst_base + "/images/" + split);
        fs::create_directories(dst_base + "/labels/" + split);
    }
}

std::vector<std::string> DatasetSplitter::getFileList(const std::string& directory) {
    std::vector<std::string> files;

    if (fs::exists(directory) && fs::is_directory(directory)) {
        for (const auto& entry : fs::directory_iterator(directory)) {
            if (fs::is_regular_file(entry.status())) {
                files.push_back(entry.path().filename().string());
            }
        }
    }

    std::sort(files.begin(), files.end());
    return files;
}

void DatasetSplitter::shuffleFiles(std::vector<std::string>& files, unsigned int seed) {
    std::mt19937 rng(seed);
    std::shuffle(files.begin(), files.end(), rng);
}

std::string DatasetSplitter::replaceExtension(const std::string& filename,
    const std::string& old_ext,
    const std::string& new_ext) {
    size_t pos = filename.rfind(old_ext);
    if (pos != std::string::npos) {
        return filename.substr(0, pos) + new_ext;
    }
    return filename;
}

void DatasetSplitter::copyFile(const std::string& src, const std::string& dst) {
    try {
        fs::copy_file(src, dst, fs::copy_options::overwrite_existing);
    }
    catch (const fs::filesystem_error& e) {
        std::cerr << "Error copying file: " << e.what() << std::endl;
    }
}

void DatasetSplitter::splitDataset(const std::string& src_img,
    const std::string& src_lbl,
    const std::string& dst_base,
    double train_ratio,
    const std::string& image_ext) {
    // Create directories
    createDirectories(dst_base);

    // Get and shuffle files
    std::vector<std::string> files = getFileList(src_img);
    shuffleFiles(files, 42);

    // Calculate split index
    int split_idx = static_cast<int>(train_ratio * files.size());

    // Copy files to train/val splits
    for (size_t i = 0; i < files.size(); ++i) {
        std::string split = (i < split_idx) ? "train" : "val";
        std::string fname = files[i];
        std::string base = replaceExtension(fname, image_ext, "");

        // Source paths
        std::string src_img_path = src_img + "/" + base + image_ext;
        std::string src_lbl_path = src_lbl + "/" + base + ".txt";

        // Destination paths
        std::string dst_img_path = dst_base + "/images/" + split + "/" + base + image_ext;
        std::string dst_lbl_path = dst_base + "/labels/" + split + "/" + base + ".txt";

        // Copy files
        copyFile(src_img_path, dst_img_path);
        copyFile(src_lbl_path, dst_lbl_path);
    }

    std::cout << "Split into train/val." << std::endl;
    std::cout << "Train: " << split_idx << " files" << std::endl;
    std::cout << "Val: " << (files.size() - split_idx) << " files" << std::endl;
}