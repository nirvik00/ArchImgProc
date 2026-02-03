#include "YoloTiledDetector.h"
#include <iostream>
#include <algorithm>
#include <chrono>

YoloTiledDetector::YoloTiledDetector(const std::string& model_path,
    float conf_threshold)
    : env_(ORT_LOGGING_LEVEL_WARNING, "YoloTiledDetector"),
    session_(nullptr),
    conf_threshold_(conf_threshold) {

    // Configure session options
    session_options_.SetIntraOpNumThreads(4);
    session_options_.SetGraphOptimizationLevel(GraphOptimizationLevel::ORT_ENABLE_ALL);

    // Create session
#ifdef _WIN32
    std::wstring model_path_w(model_path.begin(), model_path.end());
    session_ = new Ort::Session(env_, model_path_w.c_str(), session_options_);
#else
    session_ = new Ort::Session(env_, model_path.c_str(), session_options_);
#endif

    // Get allocator
    Ort::AllocatorWithDefaultOptions allocator;

    // Get input name
    Ort::AllocatedStringPtr input_name_ptr = session_->GetInputNameAllocated(0, allocator);
    input_names_storage_.push_back(std::string(input_name_ptr.get()));
    input_names_.push_back(input_names_storage_[0].c_str());

    // Get input shape
    Ort::TypeInfo input_type_info = session_->GetInputTypeInfo(0);
    auto input_tensor_info = input_type_info.GetTensorTypeAndShapeInfo();
    input_shape_ = input_tensor_info.GetShape();

    input_height_ = static_cast<int>(input_shape_[2]);
    input_width_ = static_cast<int>(input_shape_[3]);

    // Get output name
    Ort::AllocatedStringPtr output_name_ptr = session_->GetOutputNameAllocated(0, allocator);
    output_names_storage_.push_back(std::string(output_name_ptr.get()));
    output_names_.push_back(output_names_storage_[0].c_str());

    // Get output shape
    Ort::TypeInfo output_type_info = session_->GetOutputTypeInfo(0);
    auto output_tensor_info = output_type_info.GetTensorTypeAndShapeInfo();
    output_shape_ = output_tensor_info.GetShape();

    std::cout << "Model loaded successfully!" << std::endl;
    std::cout << "Input shape: [" << input_shape_[0] << ", " << input_shape_[1]
        << ", " << input_shape_[2] << ", " << input_shape_[3] << "]" << std::endl;
    std::cout << "Output shape: [" << output_shape_[0] << ", " << output_shape_[1]
        << ", " << output_shape_[2] << "]" << std::endl;
    std::cout << "Input name: " << input_names_storage_[0] << std::endl;
    std::cout << "Output name: " << output_names_storage_[0] << std::endl;
    std::cout << "Confidence threshold: " << conf_threshold_ << std::endl;
}

YoloTiledDetector::~YoloTiledDetector() {
    delete session_;
}

void YoloTiledDetector::preprocessTile(const cv::Mat& tile, float* input_data) {
    // Convert BGR to RGB
    cv::Mat rgb;
    cv::cvtColor(tile, rgb, cv::COLOR_BGR2RGB);

    // Convert to float and normalize to [0, 1]
    rgb.convertTo(rgb, CV_32F, 1.0 / 255.0);

    // HWC to CHW format
    std::vector<cv::Mat> channels(3);
    cv::split(rgb, channels);

    int channel_size = input_width_ * input_height_;
    for (int c = 0; c < 3; ++c) {
        std::memcpy(input_data + c * channel_size,
            channels[c].data,
            channel_size * sizeof(float));
    }
}

std::vector<BBox> YoloTiledDetector::postprocessOutput(float* output_data,
    int x_offset,
    int y_offset,
    int img_width,
    int img_height) {
    std::vector<BBox> boxes;

    // Output shape is [1, 84, 8400] for YOLOv8
    int num_classes = static_cast<int>(output_shape_[1]) - 4;
    int num_anchors = static_cast<int>(output_shape_[2]);

    for (int i = 0; i < num_anchors; ++i) {
        // Get bbox coordinates (center_x, center_y, width, height)
        float cx = output_data[i];
        float cy = output_data[num_anchors + i];
        float w = output_data[2 * num_anchors + i];
        float h = output_data[3 * num_anchors + i];

        // Find class with highest confidence
        float max_conf = 0.0f;
        int class_id = 0;

        for (int c = 0; c < num_classes; ++c) {
            float conf = output_data[(4 + c) * num_anchors + i];
            if (conf > max_conf) {
                max_conf = conf;
                class_id = c;
            }
        }

        // Filter by confidence threshold
        if (max_conf > conf_threshold_) {
            // Convert to corner coordinates
            float x1 = cx - w / 2.0f;
            float y1 = cy - h / 2.0f;
            float x2 = cx + w / 2.0f;
            float y2 = cy + h / 2.0f;

            // Adjust to original image space
            int full_x1 = static_cast<int>(x1) + x_offset;
            int full_y1 = static_cast<int>(y1) + y_offset;
            int full_x2 = static_cast<int>(x2) + x_offset;
            int full_y2 = static_cast<int>(y2) + y_offset;

            // Only keep boxes fully in image
            if (full_x2 > 0 && full_y2 > 0 &&
                full_x1 < img_width && full_y1 < img_height &&
                full_x2 <= img_width && full_y2 <= img_height) {

                BBox box;
                box.x1 = std::max(0, full_x1);
                box.y1 = std::max(0, full_y1);
                box.x2 = std::min(img_width, full_x2);
                box.y2 = std::min(img_height, full_y2);
                box.confidence = max_conf;
                box.class_id = class_id;

                boxes.push_back(box);
            }
        }
    }

    return boxes;
}

std::vector<BBox> YoloTiledDetector::detectOnTile(const cv::Mat& tile,
    int x_offset,
    int y_offset,
    int img_width,
    int img_height) {
    // Prepare input tensor
    size_t input_tensor_size = input_shape_[1] * input_shape_[2] * input_shape_[3];
    std::vector<float> input_tensor_values(input_tensor_size);

    preprocessTile(tile, input_tensor_values.data());

    // Create input tensor
    Ort::MemoryInfo memory_info = Ort::MemoryInfo::CreateCpu(
        OrtArenaAllocator, OrtMemTypeDefault);

    Ort::Value input_tensor = Ort::Value::CreateTensor<float>(
        memory_info,
        input_tensor_values.data(),
        input_tensor_size,
        input_shape_.data(),
        input_shape_.size()
    );

    // Run inference
    auto output_tensors = session_->Run(
        Ort::RunOptions{ nullptr },
        input_names_.data(),
        &input_tensor,
        1,
        output_names_.data(),
        1
    );

    // Get output data
    float* output_data = output_tensors[0].GetTensorMutableData<float>();

    // Post-process
    return postprocessOutput(output_data, x_offset, y_offset, img_width, img_height);
}

void YoloTiledDetector::stitchYoloResults(const std::string& image_path,
    const std::string& output_path,
    int tile_size) {
    // Load image
    cv::Mat img = cv::imread(image_path);
    if (img.empty()) {
        std::cerr << "Error: Cannot load image " << image_path << std::endl;
        return;
    }

    int H = img.rows;
    int W = img.cols;

    std::cout << "\nProcessing image: " << image_path << std::endl;
    std::cout << "Image size: " << W << "x" << H << std::endl;
    std::cout << "Tile size: " << tile_size << std::endl;

    std::vector<BBox> all_boxes;

    auto start_total = std::chrono::high_resolution_clock::now();
    int tile_count = 0;

    // Process tiles
    for (int y_offset = 0; y_offset < H; y_offset += tile_size) {
        for (int x_offset = 0; x_offset < W; x_offset += tile_size) {
            tile_count++;

            // Extract tile
            int tile_h = std::min(tile_size, H - y_offset);
            int tile_w = std::min(tile_size, W - x_offset);

            cv::Mat tile = img(cv::Rect(x_offset, y_offset, tile_w, tile_h)).clone();

            // Pad if needed
            if (tile_h < tile_size || tile_w < tile_size) {
                cv::Mat padded_tile = cv::Mat::zeros(tile_size, tile_size, CV_8UC3);
                tile.copyTo(padded_tile(cv::Rect(0, 0, tile_w, tile_h)));
                tile = padded_tile;
            }

            // Run YOLO on tile
            auto start_tile = std::chrono::high_resolution_clock::now();
            std::vector<BBox> tile_boxes = detectOnTile(tile, x_offset, y_offset, W, H);
            auto end_tile = std::chrono::high_resolution_clock::now();

            auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_tile - start_tile);

            std::cout << "Tile " << tile_count << " (" << x_offset << "," << y_offset
                << ") -> " << tile_boxes.size() << " boxes in "
                << duration.count() << " ms" << std::endl;

            // Add to all boxes
            all_boxes.insert(all_boxes.end(), tile_boxes.begin(), tile_boxes.end());
        }
    }

    auto end_total = std::chrono::high_resolution_clock::now();
    auto total_duration = std::chrono::duration_cast<std::chrono::milliseconds>(end_total - start_total);

    std::cout << "\nTotal processing time: " << total_duration.count() << " ms" << std::endl;
    std::cout << "Total boxes found: " << all_boxes.size() << std::endl;

    // Draw boxes on full image
    for (const auto& box : all_boxes) {
        cv::rectangle(img,
            cv::Point(box.x1, box.y1),
            cv::Point(box.x2, box.y2),
            cv::Scalar(0, 255, 0),
            2);

        std::ostringstream label;
        label << std::fixed << std::setprecision(2) << box.confidence;

        cv::putText(img, label.str(),
            cv::Point(box.x1, box.y1 - 5),
            cv::FONT_HERSHEY_SIMPLEX,
            0.6,
            cv::Scalar(255, 0, 0),
            2);
    }

    // Save result
    cv::imwrite(output_path, img);
    std::cout << "Saved: " << output_path << " with " << all_boxes.size() << " boxes\n" << std::endl;
}