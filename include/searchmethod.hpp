#ifndef SEARCHMETHOD_H
#define SEARCHMETHOD_H

#include "../include/parameters.hpp"

#include <vector>
#include <string>
#include <unordered_map>
#include <unordered_set>

// Contains the images that make up the working database
struct DatabaseRecord{
    // Format "HPatches folder name"/"image number (2-6)" 
    std::string image_id;
    // Frequency vector
    std::vector<float> vector;
};

// Contains a single query
struct SearchQuery{
    // HPatches folder
    std::string sequence_id;
    std::string query_id;
    // Frequency vector
    std::vector<float> vector;
};

struct SearchTimingStats{
    double trainTimeMs = 0.0;
    double buildTimeMs = 0.0;
};

// Contains the results of a single query
struct SearchResult{
    // HPatches folder
    std::string sequence_id;
    std::string query_id;
    // Top C ranked images
    std::vector<std::string> topCPhotoIds;
    
    // Comparison Metrics
    double RecallAt5 = 0.0;
    double RecallAt10 = 0.0;
    double RecallAtC = 0.0;
    double APAt10 = 0.0;
    double annOverlapC = 1.0;
    double timeElapsed = 0.0;
};


// Will contain all types of searches as static methods
class RunSearch{
    public:
        static std::vector<SearchResult> runExactSearch(
            const std::vector<DatabaseRecord>& database,
            const std::vector<SearchQuery>& queries,
            const Parameters parameters,
            SearchTimingStats* stats = nullptr
        );

        static std::vector<SearchResult> runLSHSearch(
            const std::vector<DatabaseRecord>& database,
            const std::vector<SearchQuery>& queries,
            const Parameters parameters,
            SearchTimingStats* stats = nullptr
        );

        static std::vector<SearchResult> runHypercubeSearch(
            const std::vector<DatabaseRecord>& database,
            const std::vector<SearchQuery>& queries,
            const Parameters parameters,
            SearchTimingStats* stats = nullptr
        );

        static std::vector<SearchResult> runIVFFlatSearch(
            const std::vector<std::vector<float>>& train_vectors,
            const std::vector<DatabaseRecord>& database,
            const std::vector<SearchQuery>& queries,
            const Parameters parameters,
            SearchTimingStats* stats = nullptr
        );
        
        static std::vector<SearchResult> runIVFPQSearch(
            const std::vector<std::vector<float>>& train_vectors,
            const std::vector<DatabaseRecord>& database,
            const std::vector<SearchQuery>& queries,
            const Parameters parameters,
            SearchTimingStats* stats = nullptr
        );

        // Computes ann_overlap_C against exact search results (outside search timing)
        static void computeAnnOverlap(
            std::vector<SearchResult>& approx_results,
            const std::vector<SearchResult>& exact_results
        ){
            std::unordered_map<std::string, std::unordered_set<std::string>> exact_map;
            for (const auto& er : exact_results){
                exact_map[er.sequence_id] = std::unordered_set<std::string>(
                    er.topCPhotoIds.begin(), er.topCPhotoIds.end()
                );
            }
            for (auto& ar : approx_results){
                auto it = exact_map.find(ar.sequence_id);
                if (it == exact_map.end() || it->second.empty()){
                    ar.annOverlapC = 0.0;
                    continue;
                }
                size_t common = 0;
                for (const auto& id : ar.topCPhotoIds){
                    if (it->second.find(id) != it->second.end()){
                        common++;
                    }
                }
                ar.annOverlapC = static_cast<double>(common) / static_cast<double>(it->second.size());
            }
        }
};

#endif