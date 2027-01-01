#include "../include/verification.hpp"
#include "../include/ransac.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <iostream>
#include <random>
#include <unordered_map>
#include <utility>

namespace {

// Βοηθητική δομή για κάθε υποψήφιο κατά τη διάρκεια του RANSAC και της επανακατάταξης
struct EvaluatedCandidate {
    std::string image_id;
    int originalRank = 0;
    int matchesCount = 0;
    bool validHomography = false;
    cv::Mat H;
    int inliers = 0;
    double medianError = -1.0; // -1.0 αντιστοιχεί σε NA
};

// Έλεγχος αν το image_id ανήκει στις σχετικές εικόνες (/2 έως /6) της ακολουθίας sequence_id
bool isRelevantImage(const std::string& image_id, const std::string& sequence_id, int& out_img_idx) {
    const std::string prefix = sequence_id + "/";
    if (image_id.rfind(prefix, 0) != 0) {
        return false;
    }
    std::string suffix = image_id.substr(prefix.length());
    if (suffix == "2" || suffix == "3" || suffix == "4" || suffix == "5" || suffix == "6") {
        out_img_idx = std::stoi(suffix);
        return true;
    }
    return false;
}

// Υπολογισμός Recall@5, Recall@10, Recall@C και AP@10 (παρονομαστής πάντα 5.0 για HPatches)
void computeRetrievalMetrics(
    const std::vector<std::string>& ranked_ids,
    const std::string& sequence_id,
    double& recall5,
    double& recall10,
    double& ap10,
    double* recallC = nullptr,
    int* out_hits_at_C = nullptr
) {
    int hits_at_5 = 0;
    int hits_at_10 = 0;
    int hits_at_C = 0;
    double ap_sum = 0.0;

    for (std::size_t rank = 0; rank < ranked_ids.size(); ++rank) {
        int dummy_idx = 0;
        if (isRelevantImage(ranked_ids[rank], sequence_id, dummy_idx)) {
            hits_at_C++;
            if (rank < 10) {
                hits_at_10++;
                if (rank < 5) {
                    hits_at_5++;
                }
                ap_sum += static_cast<double>(hits_at_10) / static_cast<double>(rank + 1);
            }
        }
    }

    recall5 = static_cast<double>(hits_at_5) / 5.0;
    recall10 = static_cast<double>(hits_at_10) / 5.0;
    ap10 = ap_sum / 5.0;
    if (recallC) {
        *recallC = static_cast<double>(hits_at_C) / 5.0;
    }
    if (out_hits_at_C) {
        *out_hits_at_C = hits_at_C;
    }
}

// Διάβασμα 3x3 ground-truth ομογραφίας H_1_j από το HPatches dataset
bool loadGroundTruthHomography(const std::string& filepath, cv::Mat& H_gt) {
    std::ifstream in(filepath);
    if (!in.is_open()) {
        return false;
    }
    H_gt = cv::Mat(3, 3, CV_64F);
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c) {
            if (!(in >> H_gt.at<double>(r, c))) {
                return false;
            }
        }
    }
    return true;
}

// Προβολή 2D σημείου μέσω 3x3 CV_64F ομογραφίας
bool projectPoint(const cv::Mat& H, const cv::Point2d& pt, cv::Point2d& out_pt) {
    double a = H.at<double>(0, 0) * pt.x + H.at<double>(0, 1) * pt.y + H.at<double>(0, 2);
    double b = H.at<double>(1, 0) * pt.x + H.at<double>(1, 1) * pt.y + H.at<double>(1, 2);
    double c = H.at<double>(2, 0) * pt.x + H.at<double>(2, 1) * pt.y + H.at<double>(2, 2);

    if (!std::isfinite(c) || std::abs(c) < 1e-12) {
        return false;
    }
    out_pt.x = a / c;
    out_pt.y = b / c;
    return std::isfinite(out_pt.x) && std::isfinite(out_pt.y);
}

// Πλήθος αντιστοιχίσεων με σφάλμα επαναπροβολής < tau ως προς δεδομένη ομογραφία H
int countMatchesUnderHomography(
    const cv::Mat& H,
    const std::vector<PointMatch>& matches,
    double tau
) {
    const double tau_sq = tau * tau;
    int count = 0;
    for (const auto& m : matches) {
        cv::Point2d proj;
        if (!projectPoint(H, cv::Point2d(m.queryPoint.x, m.queryPoint.y), proj)) {
            continue;
        }
        double dx = static_cast<double>(m.candidatePoint.x) - proj.x;
        double dy = static_cast<double>(m.candidatePoint.y) - proj.y;
        if (dx * dx + dy * dy < tau_sq) {
            ++count;
        }
    }
    return count;
}

// Υπολογισμός μέσου σφάλματος γωνιών E_corner σε pixels
bool computeCornerError(
    const cv::Mat& H_est,
    const cv::Mat& H_gt,
    int width,
    int height,
    double& out_mean_corner_error
) {
    if (width <= 0 || height <= 0) {
        return false;
    }

    const cv::Point2d corners[4] = {
        {0.0, 0.0},
        {static_cast<double>(width - 1), 0.0},
        {static_cast<double>(width - 1), static_cast<double>(height - 1)},
        {0.0, static_cast<double>(height - 1)}
    };

    double sum_err = 0.0;
    for (int k = 0; k < 4; ++k) {
        cv::Point2d p_est, p_gt;
        if (!projectPoint(H_est, corners[k], p_est) || !projectPoint(H_gt, corners[k], p_gt)) {
            return false;
        }
        double dx = p_est.x - p_gt.x;
        double dy = p_est.y - p_gt.y;
        sum_err += std::sqrt(dx * dx + dy * dy);
    }

    out_mean_corner_error = sum_err / 4.0;
    return std::isfinite(out_mean_corner_error);
}

} // namespace

std::vector<VerificationResults> RunVerification::runVerification(
    const std::vector<QueryCorrespondance>& QueryCorrespondances,
    const Parameters& parameters,
    const Dataset& dataset
) {
    // Χαρτογράφηση sequence_id -> φάκελος HPatches από το dataset
    std::unordered_map<std::string, std::string> seq_paths;
    const auto& seq_list = (parameters.set == Set::TEST) ? dataset.test : dataset.validation;
    for (const auto& seq : seq_list) {
        seq_paths[seq.name] = seq.path;
    }
    return runVerification(QueryCorrespondances, parameters, seq_paths);
}

std::vector<VerificationResults> RunVerification::runVerification(
    const std::vector<QueryCorrespondance>& QueryCorrespondances,
    const Parameters& parameters,
    const std::unordered_map<std::string, std::string>& seq_paths
) {
    // Ενιαία γεννήτρια τυχαίων αριθμών αρχικοποιημένη με -seed
    std::mt19937 rng(parameters.seed);

    const double tau = parameters.tau;
    const int T_max = parameters.T;
    const double p = parameters.p;
    const bool adaptive = (parameters.adaptive != 0);

    std::vector<VerificationResults> all_results;
    all_results.reserve(QueryCorrespondances.size());

    for (const auto& qc : QueryCorrespondances) {
        // Έναρξη χρονομέτρησης RANSAC + επανακατάταξης (εξαιρείται το disk I/O)
        auto t_verif_start = std::chrono::high_resolution_clock::now();

        VerificationResults res;
        res.sequence_id = qc.sequence_id;
        res.query_id = qc.query_id.empty() ? (qc.sequence_id + "/1") : qc.query_id;
        res.resultsCount = static_cast<int>(qc.imageCorrespondances.size());
        res.retrievalTimeElapsed = qc.retrievalTimeElapsed;
        res.annOverlapC = qc.annOverlapC;

        // Εκτέλεση RANSAC για κάθε υποψήφια εικόνα εντός Top_C(Q)
        const std::size_t num_cands = qc.imageCorrespondances.size();
        std::vector<EvaluatedCandidate> candidates(num_cands);

        std::vector<std::mt19937::result_type> cand_seeds(num_cands);
        for (std::size_t idx = 0; idx < num_cands; ++idx) {
            cand_seeds[idx] = rng();
        }

        for (std::size_t idx = 0; idx < num_cands; ++idx) {
            const auto& img_corr = qc.imageCorrespondances[idx];
            EvaluatedCandidate cand;
            cand.image_id = img_corr.image_id;
            cand.originalRank = img_corr.originalRank;
            cand.matchesCount = static_cast<int>(img_corr.pointMatches.size());

            std::mt19937 local_rng(cand_seeds[idx]);
            RansacOutput r_out = runRANSAC(
                img_corr.pointMatches,
                tau,
                T_max,
                p,
                adaptive,
                local_rng
            );

            cand.validHomography = r_out.valid;
            cand.H = r_out.H;
            cand.inliers = r_out.valid ? r_out.inliers : 0;
            cand.medianError = r_out.valid ? r_out.medianError : -1.0;

            candidates[idx] = std::move(cand);
        }

        // Αρχική κατάταξη (Before-Rank) & Before-* μετρικές
        std::vector<EvaluatedCandidate> original_order = candidates;
        std::sort(original_order.begin(), original_order.end(),
            [](const EvaluatedCandidate& a, const EvaluatedCandidate& b) {
                return a.originalRank < b.originalRank;
            }
        );

        std::vector<std::string> original_ids;
        original_ids.reserve(original_order.size());
        for (const auto& c : original_order) {
            original_ids.push_back(c.image_id);
        }

        std::size_t orig_top10_len = std::min<std::size_t>(10, original_ids.size());
        res.OriginalTop10PhotoIds.assign(original_ids.begin(), original_ids.begin() + orig_top10_len);
        int rel_in_topC = 0;
        computeRetrievalMetrics(
            original_ids,
            qc.sequence_id,
            res.OriginalRecallAt5,
            res.OriginalRecallAt10,
            res.OriginalAPAt10,
            &res.OriginalRecallAtC,
            &rel_in_topC
        );
        res.relevantInTopCCount = rel_in_topC;

        // Επανακατάταξη (Reranking):
        // 1. Έγκυρες εκτιμήσεις (valid_H == 1) πριν από τις άκυρες
        // 2. Φθίνον πλήθος τελικών inliers
        // 3. Αύξον διάμεσο σφάλμα επαναπροβολής (σε ισοβαθμία)
        // 4. Αύξουσα αρχική σειρά ανάκτησης (και για τις άκυρες εκτιμήσεις)
        std::vector<EvaluatedCandidate> reranked = candidates;
        std::sort(reranked.begin(), reranked.end(),
            [](const EvaluatedCandidate& a, const EvaluatedCandidate& b) {
                if (a.validHomography != b.validHomography) {
                    return a.validHomography > b.validHomography;
                }
                if (a.validHomography) {
                    if (a.inliers != b.inliers) {
                        return a.inliers > b.inliers;
                    }
                    if (std::abs(a.medianError - b.medianError) > 1e-12) {
                        return a.medianError < b.medianError;
                    }
                }
                return a.originalRank < b.originalRank;
            }
        );

        std::vector<std::string> reranked_ids;
        reranked_ids.reserve(reranked.size());
        res.rerankedCandidates.reserve(reranked.size());
        for (std::size_t k = 0; k < reranked.size(); ++k) {
            const auto& c = reranked[k];
            reranked_ids.push_back(c.image_id);

            RerankedCandidateRecord rec;
            rec.image_id = c.image_id;
            rec.rankBefore = c.originalRank;
            rec.rankAfter = static_cast<int>(k + 1);
            rec.matches = c.matchesCount;
            rec.validHomography = c.validHomography;
            rec.inliers = c.validHomography ? c.inliers : 0;
            rec.medianError = c.validHomography ? c.medianError : -1.0;
            res.rerankedCandidates.push_back(std::move(rec));
        }

        std::size_t rerank_top10_len = std::min<std::size_t>(10, reranked_ids.size());
        res.RerankedTop10PhotoIds.assign(reranked_ids.begin(), reranked_ids.begin() + rerank_top10_len);
        res.RerankedTop10Inliers.reserve(rerank_top10_len);
        res.RerankedTop10MedianErrors.reserve(rerank_top10_len);

        for (std::size_t k = 0; k < rerank_top10_len; ++k) {
            res.RerankedTop10Inliers.push_back(reranked[k].inliers);
            float med_err = (reranked[k].validHomography && reranked[k].inliers >= 4)
                                ? static_cast<float>(reranked[k].medianError)
                                : -1.0f;
            res.RerankedTop10MedianErrors.push_back(med_err);
        }

        computeRetrievalMetrics(
            reranked_ids,
            qc.sequence_id,
            res.RerankedRecallAt5,
            res.RerankedRecallAt10,
            res.RerankedAPAt10
        );

        // Λήξη χρονομέτρησης RANSAC + επανακατάταξης (πριν το διάβασμα εικόνων / GT για E_corner)
        auto t_verif_end = std::chrono::high_resolution_clock::now();
        double ransac_and_rerank_ms =
            std::chrono::duration<double, std::milli>(t_verif_end - t_verif_start).count();

        res.pureMatchingTimeElapsed = qc.matchingTimeElapsed;
        res.ransacTimeElapsed = ransac_and_rerank_ms;
        res.matchingTimeElapsed = qc.matchingTimeElapsed + ransac_and_rerank_ms;
        res.totalTimeElapsed = res.retrievalTimeElapsed + res.matchingTimeElapsed;

        // Αξιολόγηση γεωμετρικής ακρίβειας (E_corner) για σχετικά ζεύγη εντός Top_C(Q)
        auto path_it = seq_paths.find(qc.sequence_id);
        if (path_it != seq_paths.end()) {
            const std::string& seq_dir = path_it->second;
            int W = qc.queryWidth;
            int H = qc.queryHeight;
            if (W <= 0 || H <= 0) {
                cv::Mat q_img = cv::imread(seq_dir + "/1.ppm", cv::IMREAD_GRAYSCALE);
                if (!q_img.empty()) {
                    W = q_img.cols;
                    H = q_img.rows;
                }
            }

            if (W > 0 && H > 0) {
                for (const auto& cand : candidates) {
                    int rel_idx = 0;
                    if (!isRelevantImage(cand.image_id, qc.sequence_id, rel_idx)) {
                        continue;
                    }
                    if (!cand.validHomography || cand.H.empty()) {
                        continue;
                    }

                    cv::Mat H_gt;
                    std::string gt_path = seq_dir + "/H_1_" + std::to_string(rel_idx);
                    if (loadGroundTruthHomography(gt_path, H_gt)) {
                        double corner_err = 0.0;
                        if (computeCornerError(cand.H, H_gt, W, H, corner_err)) {
                            res.validHomographyCount++;
                            res.validPixelErrors.push_back(corner_err);
                            if (corner_err < 5.0) {
                                res.accurateHomographyCount++;
                            }
                        }
                    }
                }
            }
        }

        all_results.push_back(std::move(res));
    }

    return all_results;
}

std::vector<FixedPairResult> RunVerification::runFixedPairVerification(
    const std::vector<FixedPairInput>& pairs,
    const Parameters& parameters,
    const std::unordered_map<std::string, std::string>& seq_paths
) {
    std::mt19937 rng(parameters.seed);

    const double tau = parameters.tau;
    const int T_max = parameters.T;
    const double p = parameters.p;
    const bool adaptive = (parameters.adaptive != 0);

    std::vector<std::mt19937::result_type> pair_seeds(pairs.size());
    for (std::size_t idx = 0; idx < pairs.size(); ++idx) {
        pair_seeds[idx] = rng();
    }

    std::unordered_map<std::string, std::pair<int, int>> dims_cache;
    std::vector<FixedPairResult> results;
    results.reserve(pairs.size());

    for (std::size_t idx = 0; idx < pairs.size(); ++idx) {
        const auto& pair = pairs[idx];

        RansacOutput r_out;
        double ransac_ms = 0.0;
        if (pair.pointMatches.size() >= 4) {
            auto t_start = std::chrono::high_resolution_clock::now();
            std::mt19937 local_rng(pair_seeds[idx]);
            r_out = runRANSAC(
                pair.pointMatches,
                tau,
                T_max,
                p,
                adaptive,
                local_rng
            );
            auto t_end = std::chrono::high_resolution_clock::now();
            ransac_ms = std::chrono::duration<double, std::milli>(t_end - t_start).count();
        }

        FixedPairResult res;
        res.pair_id = pair.pair_id;
        res.query_id = pair.query_id;
        res.target_id = pair.target_id;
        res.sequence_id = pair.sequence_id;
        res.isRelevant = pair.isRelevant;

        res.numMatches = static_cast<int>(pair.pointMatches.size());
        res.validHomography = r_out.valid;
        res.inliers = r_out.valid ? r_out.inliers : 0;
        res.medianReprojError = (r_out.valid && r_out.inliers >= 4) ? r_out.medianError : -1.0;

        if (res.numMatches > 0 && res.validHomography) {
            res.hasEstMatchFraction = true;
            res.estMatchFraction =
                static_cast<double>(res.inliers) / static_cast<double>(res.numMatches);
        }

        res.matchingTimeMs = pair.matchingTimeMs;
        res.ransacTimeMs = ransac_ms;
        res.totalTimeMs = pair.matchingTimeMs + ransac_ms;

        // Αξιολόγηση με γνωστή H_gt (εκτός χρονομέτρησης):
        // - gt_matches & gt_match_fraction για κάθε σχετικό ζεύγος με matches > 0 (ακόμα και αν valid_H == 0)
        // - corner_px & success όταν valid_H == 1
        if (pair.isRelevant) {
            int rel_idx = 0;
            bool query_is_first = pair.query_id.empty() || pair.query_id == (pair.sequence_id + "/1");
            if (query_is_first && isRelevantImage(pair.target_id, pair.sequence_id, rel_idx)) {
                auto path_it = seq_paths.find(pair.sequence_id);
                if (path_it != seq_paths.end()) {
                    const std::string& seq_dir = path_it->second;
                    cv::Mat H_gt;
                    std::string gt_path = seq_dir + "/H_1_" + std::to_string(rel_idx);
                    if (loadGroundTruthHomography(gt_path, H_gt)) {
                        if (res.numMatches > 0) {
                            res.gtMatches = countMatchesUnderHomography(H_gt, pair.pointMatches, tau);
                            res.hasGtMatchFraction = true;
                            res.gtMatchFraction =
                                static_cast<double>(res.gtMatches) / static_cast<double>(res.numMatches);
                        }

                        if (r_out.valid && !r_out.H.empty()) {
                            int W = pair.queryWidth;
                            int H = pair.queryHeight;
                            if (W <= 0 || H <= 0) {
                                auto dim_it = dims_cache.find(pair.sequence_id);
                                if (dim_it != dims_cache.end()) {
                                    W = dim_it->second.first;
                                    H = dim_it->second.second;
                                } else {
                                    cv::Mat q_img = cv::imread(seq_dir + "/1.ppm", cv::IMREAD_GRAYSCALE);
                                    if (!q_img.empty()) {
                                        W = q_img.cols;
                                        H = q_img.rows;
                                        dims_cache[pair.sequence_id] = {W, H};
                                    }
                                }
                            }

                            if (W > 0 && H > 0) {
                                double corner_err = 0.0;
                                if (computeCornerError(r_out.H, H_gt, W, H, corner_err)) {
                                    res.hasCornerError = true;
                                    res.cornerError = corner_err;
                                    res.accurateAt5 = (corner_err < 5.0);
                                }
                            }
                        }
                    }
                }
            }
        }

        results.push_back(std::move(res));
    }

    return results;
}