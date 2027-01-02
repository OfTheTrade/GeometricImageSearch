#ifndef VOCABULARY_H
#define VOCABULARY_H

#include "../include/parameters.hpp"
#include "../include/siftdata.hpp"

#include <opencv2/opencv.hpp>
#include <string>
#include <vector>

// Stores/Computes the kmeans centers
class Vocabulary{
    public:
        // The result of the kmeans lies here
        cv::Mat centers;

        // Execute the kmeans with the precalculated siftdata
        bool train(const Parameters& parameters, const std::vector<SiftData>& train_data);

        // Cache to vocab.f32
        bool cache(const std::string& cache_path) const;
};

#endif
