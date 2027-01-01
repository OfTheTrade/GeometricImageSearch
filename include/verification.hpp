#ifndef VERIFICATION_H
#define VERIFICATION_H

#include "../include/parameters.hpp"
#include "../include/dataset.hpp"

#include <opencv2/opencv.hpp>
#include <unordered_map>

// Struct to hold a single keypoint correspondence between two images
struct PointMatch{
    cv::Point2f queryPoint;
    cv::Point2f candidatePoint;
};

// Struct to contain the correspondance data for a single image
struct ImageCorrespondance{
    // Format "HPatches folder name"/"image number (2-6)" 
    std::string image_id;
    // Rank in the initial search (1-based)
    int originalRank;
    // Up to M matches of this images keypoints
    std::vector<PointMatch> pointMatches;
};

// Struct to contain the correspondance data of all images of a query/folder, to be given to the RANSAC
struct QueryCorrespondance{
    // HPatches folder
    std::string sequence_id;
    // Full query id (e.g. "<seq>/1")
    std::string query_id;
    // Optional cached dimensions of query image (avoids imread if > 0)
    int queryWidth = 0;
    int queryHeight = 0;
    // Time for comparison metrics
    double retrievalTimeElapsed = 0.0;
    double matchingTimeElapsed = 0.0;
    // ANN overlap@C vs Exact (1.0 for Exact)
    double annOverlapC = 1.0;
    // Up to C candidate images with their point matches
    std::vector<ImageCorrespondance> imageCorrespondances;
};

// Full per-candidate record for results-classic.tsv / results-lg.tsv (retrieval mode)
struct RerankedCandidateRecord{
    std::string image_id;
    int rankBefore = 0;
    int rankAfter = 0;
    int matches = 0;
    bool validHomography = false;
    int inliers = 0;
    double medianError = -1.0; // -1.0 => NA
};

// The results of the RANSAC and reranking that will be printed out
struct VerificationResults{
    // HPatches folder
    std::string sequence_id;
    std::string query_id;
    int resultsCount = 0;

    // Original top 10 ranked images 
    std::vector<std::string> OriginalTop10PhotoIds;
    // Original Comparison Metrics
    double OriginalRecallAt5 = 0.0;
    double OriginalRecallAt10 = 0.0;
    double OriginalRecallAtC = 0.0;
    double OriginalAPAt10 = 0.0;
    double annOverlapC = 1.0;

    // Top 10 ranked images after reranking
    std::vector<std::string> RerankedTop10PhotoIds;
    // Comparison Metrics after reranking
    double RerankedRecallAt5 = 0.0;
    double RerankedRecallAt10 = 0.0;
    double RerankedAPAt10 = 0.0;

    // New comparison metrics
    std::vector<int> RerankedTop10Inliers; 
    std::vector<float> RerankedTop10MedianErrors;

    // All c <= C reranked candidates for retrieval results-*.tsv
    std::vector<RerankedCandidateRecord> rerankedCandidates;

    // Homography metrics
    int relevantInTopCCount = 0;
    int validHomographyCount = 0;
    std::vector<double> validPixelErrors; 
    int accurateHomographyCount = 0; // Pixel error < 5 pixels
    
    // Time taken to retrieve the original ranked images
    double retrievalTimeElapsed = 0.0;
    // Pure matching time (Classic or LightGlue)
    double pureMatchingTimeElapsed = 0.0;
    // Pure RANSAC + reranking time
    double ransacTimeElapsed = 0.0;
    // Combined Stage 2 time (matching + RANSAC + reranking)
    double matchingTimeElapsed = 0.0;
    // Total time taken for processing the querry
    double totalTimeElapsed = 0.0;
};

// Input for -mode fixed (single image pair with correspondences)
struct FixedPairInput{
    std::string pair_id;
    std::string query_id;
    std::string target_id;
    std::string sequence_id;
    bool isRelevant = false;
    int queryWidth = 0;
    int queryHeight = 0;
    double matchingTimeMs = 0.0;
    std::vector<PointMatch> pointMatches;
};

// Output of RANSAC + geometric evaluation for a single fixed pair
struct FixedPairResult{
    std::string pair_id;
    std::string query_id;
    std::string target_id;
    std::string sequence_id;
    bool isRelevant = false;

    int numMatches = 0;
    int gtMatches = 0;
    bool hasGtMatchFraction = false;
    double gtMatchFraction = -1.0;   // -1.0 => NA

    bool validHomography = false;
    int inliers = 0;
    bool hasEstMatchFraction = false;
    double estMatchFraction = -1.0;  // -1.0 => NA
    double medianReprojError = -1.0; // -1.0 => NA

    bool hasCornerError = false;
    double cornerError = -1.0;       // -1.0 => NA
    bool accurateAt5 = false;

    double matchingTimeMs = 0.0;
    double ransacTimeMs = 0.0;
    double totalTimeMs = 0.0;
};

// Execute the verification with static methods
class RunVerification{
    public:
        static std::vector<VerificationResults> runVerification(
                const std::vector<QueryCorrespondance>& QueryCorrespondances,
                const Parameters& parameters,
                const Dataset& dataset
        );

        static std::vector<VerificationResults> runVerification(
                const std::vector<QueryCorrespondance>& QueryCorrespondances,
                const Parameters& parameters,
                const std::unordered_map<std::string, std::string>& seq_paths
        );

        static std::vector<FixedPairResult> runFixedPairVerification(
                const std::vector<FixedPairInput>& pairs,
                const Parameters& parameters,
                const std::unordered_map<std::string, std::string>& seq_paths
        );
};

#endif