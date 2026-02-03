#pragma once
#include<opencv2/opencv.hpp>
#include<opencv2/dnn.hpp>
#include<iostream>

class ProcessImage
{
private:
	cv::Mat img;
public:
	ProcessImage(cv::Mat _img);
	int test();
	void generateSeedPoints(int, int);
	void findContours();
};

