#ifndef TSV_IO_HPP
#define TSV_IO_HPP

#include "../include/verification.hpp"

#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

// Μία εγγραφή του pairs.tsv: query_id \t target_id \t rank
struct PairRecord {
    std::string query_id;
    std::string target_id;
    int rank = 0; // 1-based (retrieval: αρχική θέση, fixed: j - 1)
};

// Μία εγγραφή των classic.tsv / lg.tsv: query_id \t target_id \t K \t ms [\t i_0 \t j_0 ...]
struct MatchRecord {
    std::string query_id;
    std::string target_id;
    double match_ms = 0.0;
    std::vector<std::pair<int, int>> index_pairs; // (query_kp_idx, target_kp_idx), 0-based
};

// Μεταδεδομένα εκτέλεσης για την προαιρετική σύνοψη ανάκτησης (Ενότητα 5)
struct RetrievalSummaryConfig {
    std::string split;          // "validation" ή "test"
    int D = 0;                  // Ζητούμενο D (ή πραγματικό πλήθος distractors)
    std::string index_name;     // "exact", "lsh", "hypercube", "ivfflat", "ivfpq"
    std::string representation; // "bovw" ή "dino"
    int C = 50;
};

namespace TsvIO {

// Γράφει το pairs.tsv (UTF-8, χωρίς επικεφαλίδα, TAB-separated)
bool writePairsTsv(
    const std::string& filepath,
    const std::vector<PairRecord>& pairs
);

// Διαβάζει το pairs.tsv
bool readPairsTsv(
    const std::string& filepath,
    std::vector<PairRecord>& out_pairs
);

// Γράφει τα classic.tsv ή lg.tsv (για K=0 γράφει μόνο τα 4 πρώτα πεδία)
bool writeMatchesTsv(
    const std::string& filepath,
    const std::vector<MatchRecord>& matches
);

// Διαβάζει και ελέγχει αυστηρά τα classic.tsv / lg.tsv ως προς το pairs.tsv:
// ακριβώς μία εγγραφή ανά ζητημένο ζεύγος (χωρίς άγνωστα IDs, διπλότυπα ή ελλείψεις)
// ακριβώς 2*K ακέραιοι δείκτες εντός ορίων [0, m_query) και [0, m_target)
// Επιστρέφει τις εγγραφές στη σειρά του expected_pairs.
bool readMatchesTsv(
    const std::string& filepath,
    const std::vector<PairRecord>& expected_pairs,
    const std::unordered_map<std::string, int>& keypoint_counts,
    std::vector<MatchRecord>& out_matches
);

// Γράφει results-classic.tsv / results-lg.tsv για -mode retrieval:
// query_id target_id rank_before rank_after matches valid_H inliers median_px
bool writeRetrievalResultsTsv(
    const std::string& filepath,
    const std::vector<VerificationResults>& results
);

// Γράφει results-classic.tsv / results-lg.tsv για -mode fixed:
// query_id target_id matches gt_matches gt_match_fraction inliers est_match_fraction
// valid_H corner_px success match_ms ransac_ms
bool writeFixedResultsTsv(
    const std::string& filepath,
    const std::vector<FixedPairResult>& results
);

// Γράφει το queries.tsv για -mode retrieval (μία γραμμή ανά ερώτημα και matcher):
// query_id matcher candidates recall_C ann_overlap_C R5_before R10_before AP10_before
// R5_after R10_after AP10_after search_ms match_ms verify_ms total_ms
bool writeQueriesTsv(
    const std::string& filepath,
    const std::vector<std::pair<std::string, std::vector<VerificationResults>>>& matcher_results
);

// Γράφει το summary-fixed.tsv (μία γραμμή ανά matcher του split):
// split matcher mean_gt_fraction mean_est_fraction mean_corner_px success_rate
bool writeFixedSummaryTsv(
    const std::string& filepath,
    const std::string& split_name,
    const std::vector<std::pair<std::string, std::vector<FixedPairResult>>>& matcher_results
);

// Γράφει συγκεντρωτικό TSV ανάκτησης για τους πίνακες της Ενότητας 5
bool writeRetrievalSummaryTsv(
    const std::string& filepath,
    const RetrievalSummaryConfig& config,
    const std::vector<std::pair<std::string, std::vector<VerificationResults>>>& matcher_results
);

} // namespace TsvIO

#endif // TSV_IO_HPP