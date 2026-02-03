#pragma once
#include <opencv2/opencv.hpp>
#include <onnxruntime_cxx_api.h>
#include <vector>
#include <string>

struct BBox {
    int x1, y1, x2, y2;
    float confidence;
    int class_id;
};

class YoloTiledDetector {
public:
    YoloTiledDetector(const std::string& model_path,
        float conf_threshold = 0.25);
    ~YoloTiledDetector();

    void stitchYoloResults(const std::string& image_path,
        const std::string& output_path,
        int tile_size = 512);

private:
    void preprocessTile(const cv::Mat& tile, float* input_data);
    std::vector<BBox> detectOnTile(const cv::Mat& tile,
        int x_offset,
        int y_offset,
        int img_width,
        int img_height);
    std::vector<BBox> postprocessOutput(float* output_data,
        int x_offset,
        int y_offset,
        int img_width,
        int img_height);

    Ort::Env env_;
    Ort::Session* session_;
    Ort::SessionOptions session_options_;

    // CHANGED: Use std::string for storage
    std::vector<std::string> input_names_storage_;
    std::vector<std::string> output_names_storage_;
    std::vector<const char*> input_names_;
    std::vector<const char*> output_names_;

    std::vector<int64_t> input_shape_;
    std::vector<int64_t> output_shape_;

    float conf_threshold_;
    int input_width_;
    int input_height_;
};