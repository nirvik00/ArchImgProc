#pragma once

#include <opencv2/opencv.hpp>
#include <string>

class SplitImg
{
public:
	SplitImg(std::string&, std::string&, int t, int o);
    void splitImageWithOverlap();
private:
	int tileSize = 512;
	int overlap = 100;
	std::string inputPath;
	std::string outputPath;
	int countFilesNonRecursive(const std::string& );
};

