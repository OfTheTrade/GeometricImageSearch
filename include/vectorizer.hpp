#ifndef VECTORIZER_H
#define VECTORIZER_H

#include "../include/vocabulary.hpp"
#include "../include/siftdata.hpp"

#include <string>
#include <vector>
#include <opencv2/opencv.hpp>
#include <random>

class Vectorizer{
    public:
        // Extracts up to S descriptors from an image and turns nonzero ones to RootSift.
        // Returns true if successful, false in failure
        static bool extractRootSift(const std::string& img_path, int max_keypoints, std::mt19937& rng, const cv::Ptr<cv::SIFT>& sift, SiftData& siftData);
        // Runs vectorization on each image 
        // Returns true if successful, false in failure
        static bool encodeBOVW(const std::vector<float>& img_vector,
                                const SiftData& siftData,
                                const Vocabulary& vocabulary                    
        );
};

#endif