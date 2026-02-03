#include "ProcessImage.h"
#include <opencv2/opencv.hpp>
#include <opencv2/dnn.hpp>
#include <vector>

ProcessImage::ProcessImage(cv::Mat _img) {
	img = _img;
}

int ProcessImage::test() {
	auto start = std::chrono::high_resolution_clock::now();
	std::cout << "hello" << std::endl;
	if(img.empty()) {
		std::cerr << "Failed to load image\n";
		return -1;
	}
	int w = img.cols;
	int h = img.rows;

	cv::rectangle(img,cv::Point(50,50),cv::Point(200,200),cv::Scalar(255,0,0),3);

	if (!cv::imwrite("output.png", img)) {
		std::cerr << "Failed to write image\n";
		return -1;
	}
	auto end = std::chrono::high_resolution_clock::now();
	std::chrono::duration<double> elapsed = end - start;
	std::cout << "time taken to find contours  = " << elapsed.count() << "s/n";
	return 0;
}

void ProcessImage::generateSeedPoints(int w, int h) {	
	for (int i = 0; i < w; i++) {
		for (int j = 0; j < h; j++) {

		}
	}
}