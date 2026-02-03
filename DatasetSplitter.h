#pragma once
#include <string>
#include <vector>

class DatasetSplitter
{
public:
    DatasetSplitter();

    void splitDataset(const std::string& src_img,
        const std::string& src_lbl,
        const std::string& dst_base,
        double train_ratio = 0.8,
        const std::string& image_ext = ".png");

private:
    void createDirectories(const std::string& dst_base);
    std::vector<std::string> getFileList(const std::string& directory);
    void shuffleFiles(std::vector<std::string>& files, unsigned int seed = 42);
    std::string replaceExtension(const std::string& filename,
        const std::string& old_ext,
        const std::string& new_ext = "");
    void copyFile(const std::string& src, const std::string& dst);
};