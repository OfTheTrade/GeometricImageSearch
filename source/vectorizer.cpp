#include "../include/vectorizer.hpp"

#include <cmath>
#include <iostream>
#include <algorithm>
#include <random>
#include <vector>


bool Vectorizer::extractRootSift(const std::string& img_path, int max_keypoints, std::mt19937& rng, const cv::Ptr<cv::SIFT>& sift, SiftData& siftData){
    if (sift.empty()){
        std::cerr << "Invalid SIFT detector" << std::endl;
        return false;
    }

    cv::Mat img = cv::imread(img_path, cv::IMREAD_GRAYSCALE);

    if (img.empty()){
        std::cerr << "Warning: Unable to read image file: (" << img_path << ")" << std::endl;
        return false;
    }

    

    // Extract the sift descriptors using opencv
    std::vector<cv::KeyPoint> raw_keypoints;
    cv::Mat raw_descriptors;
    sift->detectAndCompute(img, cv::noArray(), raw_keypoints, raw_descriptors);

    if (raw_descriptors.empty()){
        std::cerr << "Image with no sift descriptors: (" << img_path << ")" << std::endl;
        return false;
    }

    std::vector<cv::KeyPoint> nonzero_keypoints;
    std::vector<float> nonzero_descriptors;
    int raw_descriptor_ammount = raw_descriptors.rows;
    int nonzero_descriptor_ammount = 0;

    nonzero_keypoints.reserve(raw_descriptor_ammount);
    nonzero_descriptors.reserve(static_cast<size_t>(raw_descriptor_ammount) * 128);

    for (int i = 0; i < raw_descriptor_ammount; i++){
        // For each row (descriptor) calculate the norm, for both
        // Checking it's nonzero status and for using it to calculate 
        // the RootSift version
        double sum = 0.0;
        for (int j = 0; j < 128; j++){
            float pos_value = std::max(0.0f, raw_descriptors.at<float>(i,j));
            sum += static_cast<double>(pos_value);
        }

        // Discard descriptors with non positive sums
        if (sum <= 0) continue;

        nonzero_keypoints.push_back(raw_keypoints[i]);
        for (int j = 0; j < 128; j++){
            float pos_value = std::max(0.0f, raw_descriptors.at<float>(i,j));
            nonzero_descriptors.push_back(static_cast<float>(std::sqrt(static_cast<double>(pos_value) / sum)));
        }
        nonzero_descriptor_ammount++;

    }

    if (nonzero_descriptor_ammount <= 0){
        std::cerr << "Image with no nonzero descriptors: (" << img_path << ")" << std::endl;
        return false;
    }

    // Images will for sure be accepted
    // Store image pixel size
    siftData.width = img.cols;
    siftData.height = img.rows;

    // Not all raw descriptors fit
    if (nonzero_descriptor_ammount > max_keypoints){
        
        // Holds the new, shuffled index at each (original) index.
        std::vector<int> shuffled_indices(nonzero_descriptor_ammount);
        for (int k = 0; k < nonzero_descriptor_ammount; k++){
            shuffled_indices[k] = k;
        }
        std::shuffle(shuffled_indices.begin(), shuffled_indices.end(), rng);

        cv::Mat rootsift_descriptors(max_keypoints, 128, CV_32F);
        siftData.keypoints.reserve(max_keypoints);

        // Add S, randomly chosen (seeded) from the entire extracted total, raw descriptors to the siftData.
        for (int i = 0; i < max_keypoints; i++){
            int shuffled_i = shuffled_indices[i];
            siftData.keypoints.push_back(nonzero_keypoints[shuffled_i]);
            for (int j = 0; j < 128; j++){
                rootsift_descriptors.at<float>(i, j) = nonzero_descriptors[static_cast<size_t>(shuffled_i) * 128 + j];
            }
        }
        siftData.descriptors = rootsift_descriptors;


    // All raw descriptors fit
    }else{
        cv::Mat rootsift_descriptors(nonzero_descriptor_ammount, 128, CV_32F);
        siftData.keypoints.reserve(nonzero_descriptor_ammount);

        // Add raw descriptors to the siftdata of current picture
        for (int i = 0; i < nonzero_descriptor_ammount; i++){
            siftData.keypoints.push_back(nonzero_keypoints[i]);
            for (int j = 0; j < 128; j++){
                rootsift_descriptors.at<float>(i, j) = nonzero_descriptors[static_cast<size_t>(i) * 128 + j];
            }
        }
        siftData.descriptors = rootsift_descriptors;
    }

    return true;
}