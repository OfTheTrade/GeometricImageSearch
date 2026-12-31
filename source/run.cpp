#include "../include/run.hpp"

bool run(Parameters parameters){
    return true;
}

// The old main here for safekeeping

/*
#include <iostream>

#include "../include/parameters.hpp"
#include "../include/dataset.hpp"
#include "../include/vocabulary.hpp"
#include "../include/database.hpp"
#include "../include/verification.hpp"
#include "../include/featurematching.hpp"
#include "../include/prepare.hpp"
#include "../include/run.hpp"

#include <filesystem>
#include <fstream>
#include <cmath>
#include <opencv2/opencv.hpp>


// If this is turned on, make sure to delete "vocabulary_cache.xml" if any parameters affecting the kmeans,
// like -vocab, -S, -seed or the splitfile are changed between executions.
// I don't want to mess up any automatic checks, so this is off by default
bool USE_VOCABULART_CACHE = false;

int main(int argc, char* args[]){
    cv::setNumThreads(1);
    // Store/Check the input parameters
    Parameters parameters;
    if (!parameters.parseArgv(argc, args)){
        return 1;
    }

    // Store/Check the contents of the splitfile
    Dataset dataset;
    if (!dataset.parseDataset(parameters)){
        return 1;
    }

    // Train/Load the vocabulary
    Vocabulary vocabulary;

    std::string vocabulary_filename = "vocabulary_cache.xml";
    // If the file is present, load the vocab from there
    if (std::filesystem::exists(vocabulary_filename) && USE_VOCABULART_CACHE){
        std::cerr << "Vocabulary cache file (" << vocabulary_filename << ") found. Skipped calculating centers manually."
        << std:: endl << "(Make sure to delete the cache file if you want to use different parameters that affect the vocabulary training, like -S, -K, -seed or the splitfile)" << std::endl;
    
        cv::FileStorage storage_file(vocabulary_filename, cv::FileStorage::READ);
        storage_file["centers"] >> vocabulary.centers;
        storage_file.release();
    // If not, calculate it normally
    }else{
        if (USE_VOCABULART_CACHE == true) std::cerr << "Vocabulary cache file (" << vocabulary_filename << ") not found. ";
        std::cerr << "Calculating centers manually." << std::endl;
    
        if (!vocabulary.train(parameters, dataset)){
            return 1;
        }

        // And also store the results for future use
        cv::FileStorage storage_file(vocabulary_filename, cv::FileStorage::WRITE);
        storage_file << "centers" << vocabulary.centers;
        storage_file.release();
    }

    // Construct the database
    Database database;
    if (!database.build(parameters, vocabulary, dataset)){
        return 1;
    }

    // Execute the correct type of search
    std::vector<SearchResult> results;
    if (parameters.searchMethod == SearchMethod::EXACT){
        results = RunSearch::runExactSearch(database.databaseRecords, database.searchQueries, parameters);
    }else if (parameters.searchMethod == SearchMethod::LSH){
        results = RunSearch::runLSHSearch(database.databaseRecords, database.searchQueries, parameters);
    }else if (parameters.searchMethod == SearchMethod::HYPERCUBE){
        results = RunSearch::runHypercubeSearch(database.databaseRecords, database.searchQueries, parameters);
    }else if (parameters.searchMethod == SearchMethod::IVFFLAT){
        // TODO (Part 3): replace with training split vectors from cache
        std::vector<std::vector<float>> train_vectors;
        train_vectors.reserve(database.databaseRecords.size());
        for (const auto& rec : database.databaseRecords) train_vectors.push_back(rec.vector);
        results = RunSearch::runIVFFlatSearch(train_vectors, database.databaseRecords, database.searchQueries, parameters);
    }else if (parameters.searchMethod == SearchMethod::IVFPQ){
        // TODO (Part 3): replace with training split vectors from cache
        std::vector<std::vector<float>> train_vectors;
        train_vectors.reserve(database.databaseRecords.size());
        for (const auto& rec : database.databaseRecords) train_vectors.push_back(rec.vector);
        results = RunSearch::runIVFPQSearch(train_vectors, database.databaseRecords, database.searchQueries, parameters);
    }

    // Execute SIFT feature matching
    std::vector<QueryCorrespondance> correspondances;
    FeatureMatcher matcher{correspondances};
    if (!matcher.runMatching(results, database, parameters)){
        std::cerr << "Error during feature matching." << std::endl;
        return 1;
    }

    // Execute RANSAC, reranking and evaluation
    std::vector<VerificationResults> verification_results = 
        RunVerification::runVerification(correspondances, parameters, dataset);


    // Attempt to open/create output file
    // If that fails, default to printing to stdout
    std::ostream* output = &std::cout;
    std::ofstream output_file(parameters.output_path);

    if (output_file.is_open()){
        output = &output_file;
    }else{
        std::cerr << "Output file could not be opened/created. Defaulting output to stdout!" << std::endl;
    }

    // Print the name of the search method used
    if (parameters.searchMethod == SearchMethod::EXACT){
        *output << "Exact Search" << std::endl; 
    }else if (parameters.searchMethod == SearchMethod::LSH){
        *output << "LSH" << std::endl; 
    }else if (parameters.searchMethod == SearchMethod::HYPERCUBE){
        *output << "Hypercube" << std::endl; 
    }else if (parameters.searchMethod == SearchMethod::IVFFLAT){
        *output << "IVFFlat" << std::endl; 
    }else if (parameters.searchMethod == SearchMethod::IVFPQ){
        *output << "IVFPQ" << std::endl; 
    }

    double sum_before_r5 = 0.0, sum_before_r10 = 0.0, sum_before_ap10 = 0.0;
    double sum_after_r5 = 0.0, sum_after_r10 = 0.0, sum_after_ap10 = 0.0;
    double sum_candidate_time = 0.0, sum_verification_time = 0.0, sum_total_time = 0.0;

    int total_valid_homographies = 0;
    int total_accurate_homographies = 0;
    double sum_corner_errors = 0.0;

    for (const auto& vr : verification_results){
        *output << "Query: " << vr.sequence_id << std::endl;
        *output << "Candidates: " << vr.resultsCount << std::endl;

        for (std::size_t j = 0; j < vr.OriginalTop10PhotoIds.size(); ++j){
            *output << "Before-Rank-" << (j + 1) << ": " << vr.OriginalTop10PhotoIds[j] << std::endl;
        }

        for (std::size_t j = 0; j < vr.RerankedTop10PhotoIds.size(); ++j){
            *output << "After-Rank-" << (j + 1) << ": " << vr.RerankedTop10PhotoIds[j] << std::endl;
        }

        for (std::size_t j = 0; j < vr.RerankedTop10Inliers.size(); ++j){
            *output << "After-Inliers-" << (j + 1) << ": " << vr.RerankedTop10Inliers[j] << std::endl;
        }

        for (std::size_t j = 0; j < vr.RerankedTop10MedianErrors.size(); ++j){
            *output << "After-MedianError-" << (j + 1) << ": ";
            if (vr.RerankedTop10MedianErrors[j] < 0.0f){
                *output << "NA" << std::endl;
            }else{
                *output << vr.RerankedTop10MedianErrors[j] << std::endl;
            }
        }

        *output << "Before-Recall@5: " << vr.OriginalRecallAt5 << std::endl
                << "Before-Recall@10: " << vr.OriginalRecallAt10 << std::endl
                << "Before-AP@10: " << vr.OriginalAPAt10 << std::endl
                << "After-Recall@5: " << vr.RerankedRecallAt5 << std::endl
                << "After-Recall@10: " << vr.RerankedRecallAt10 << std::endl
                << "After-AP@10: " << vr.RerankedAPAt10 << std::endl;

        sum_before_r5 += vr.OriginalRecallAt5;
        sum_before_r10 += vr.OriginalRecallAt10;
        sum_before_ap10 += vr.OriginalAPAt10;

        sum_after_r5 += vr.RerankedRecallAt5;
        sum_after_r10 += vr.RerankedRecallAt10;
        sum_after_ap10 += vr.RerankedAPAt10;

        sum_candidate_time += vr.retrievalTimeElapsed;
        sum_verification_time += vr.matchingTimeElapsed;
        sum_total_time += vr.totalTimeElapsed;

        total_valid_homographies += vr.validHomographyCount;
        total_accurate_homographies += vr.accurateHomographyCount;
        for (double err : vr.validPixelErrors){
            sum_corner_errors += err;
        }
    }

    std::size_t num_queries = verification_results.size();
    if (num_queries > 0){
        double total_relevant_pairs = static_cast<double>(num_queries * 5);
        double valid_homography_rate = static_cast<double>(total_valid_homographies) / total_relevant_pairs;
        double accurate_homography_rate = static_cast<double>(total_accurate_homographies) / total_relevant_pairs;

        *output << "MeanBeforeRecall@5: " << (sum_before_r5 / num_queries) << std::endl
                << "MeanBeforeRecall@10: " << (sum_before_r10 / num_queries) << std::endl
                << "MeanBeforeMAP@10: " << (sum_before_ap10 / num_queries) << std::endl
                << "MeanAfterRecall@5: " << (sum_after_r5 / num_queries) << std::endl
                << "MeanAfterRecall@10: " << (sum_after_r10 / num_queries) << std::endl
                << "MeanAfterMAP@10: " << (sum_after_ap10 / num_queries) << std::endl
                << "AverageCandidateTimeMs: " << (sum_candidate_time / num_queries) << std::endl
                << "AverageVerificationTimeMs: " << (sum_verification_time / num_queries) << std::endl
                << "AverageTotalTimeMs: " << (sum_total_time / num_queries) << std::endl
                << "ValidHomographyRate: " << valid_homography_rate << std::endl
                << "AccurateHomographyRate5px: " << accurate_homography_rate << std::endl
                << "MeanCornerErrorPx: ";

        if (total_valid_homographies > 0){
            *output << (sum_corner_errors / total_valid_homographies) << std::endl;
        }else{
            *output << "NA" << std::endl;
        }
    }else{
        *output << "No search results found" << std::endl;
    }

    if (output_file.is_open()){
        output_file.close();
    }

    return 0;
}

*/