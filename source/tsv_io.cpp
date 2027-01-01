#include "../include/tsv_io.hpp"

#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <locale>
#include <sstream>
#include <string>
#include <unordered_map>

namespace {

// Αφαίρεση τυχόν '\r' στο τέλος γραμμής (CRLF ασφάλεια σε WSL/Windows)
void stripCR(std::string& line) {
    if (!line.empty() && line.back() == '\r') {
        line.pop_back();
    }
}

// Διάσπαση γραμμής αυστηρά στον χαρακτήρα TAB ('\t')
std::vector<std::string> splitTab(const std::string& line) {
    std::vector<std::string> fields;
    std::size_t start = 0;
    while (true) {
        std::size_t pos = line.find('\t', start);
        if (pos == std::string::npos) {
            fields.push_back(line.substr(start));
            break;
        }
        fields.push_back(line.substr(start, pos - start));
        start = pos + 1;
    }
    return fields;
}

bool parseIntStrict(const std::string& s, int& out_val) {
    if (s.empty()) return false;
    try {
        std::size_t pos = 0;
        int val = std::stoi(s, &pos);
        if (pos != s.size()) return false;
        out_val = val;
        return true;
    } catch (...) {
        return false;
    }
}

bool parseDoubleStrict(const std::string& s, double& out_val) {
    if (s.empty()) return false;
    std::istringstream iss(s);
    iss.imbue(std::locale::classic());
    double val = 0.0;
    iss >> val;
    if (iss.fail() || !iss.eof() || !std::isfinite(val)) {
        return false;
    }
    out_val = val;
    return true;
}

std::string formatDouble(double val) {
    if (!std::isfinite(val)) {
        return "NA";
    }
    std::ostringstream oss;
    oss.imbue(std::locale::classic());
    oss << std::fixed << std::setprecision(6) << val;
    return oss.str();
}

std::string makePairKey(const std::string& q, const std::string& t) {
    return q + '\t' + t;
}

} // namespace

namespace TsvIO {

bool writePairsTsv(
    const std::string& filepath,
    const std::vector<PairRecord>& pairs
) {
    std::ofstream out(filepath);
    if (!out.is_open()) {
        std::cerr << "[TsvIO] Failed to open pairs file for writing: " << filepath << std::endl;
        return false;
    }
    out.imbue(std::locale::classic());

    for (const auto& p : pairs) {
        out << p.query_id << '\t' << p.target_id << '\t' << p.rank << '\n';
    }
    return out.good();
}

bool readPairsTsv(
    const std::string& filepath,
    std::vector<PairRecord>& out_pairs
) {
    out_pairs.clear();
    std::ifstream in(filepath);
    if (!in.is_open()) {
        std::cerr << "[TsvIO] Failed to open pairs file for reading: " << filepath << std::endl;
        return false;
    }

    std::string line;
    std::size_t line_no = 0;
    while (std::getline(in, line)) {
        ++line_no;
        stripCR(line);
        if (line.empty()) continue;

        auto fields = splitTab(line);
        if (fields.size() != 3) {
            std::cerr << "[TsvIO] Malformed pairs.tsv at line " << line_no
                      << ": expected 3 fields, got " << fields.size() << std::endl;
            return false;
        }

        int rank = 0;
        if (fields[0].empty() || fields[1].empty() || !parseIntStrict(fields[2], rank) || rank < 1) {
            std::cerr << "[TsvIO] Invalid pair entry at line " << line_no << std::endl;
            return false;
        }

        out_pairs.push_back({fields[0], fields[1], rank});
    }

    return true;
}

bool writeMatchesTsv(
    const std::string& filepath,
    const std::vector<MatchRecord>& matches
) {
    std::ofstream out(filepath);
    if (!out.is_open()) {
        std::cerr << "[TsvIO] Failed to open matches file for writing: " << filepath << std::endl;
        return false;
    }
    out.imbue(std::locale::classic());

    for (const auto& rec : matches) {
        const std::size_t K = rec.index_pairs.size();
        out << rec.query_id << '\t'
            << rec.target_id << '\t'
            << K << '\t'
            << formatDouble(rec.match_ms);
        for (const auto& idx_pair : rec.index_pairs) {
            out << '\t' << idx_pair.first << '\t' << idx_pair.second;
        }
        out << '\n';
    }
    return out.good();
}

bool readMatchesTsv(
    const std::string& filepath,
    const std::vector<PairRecord>& expected_pairs,
    const std::unordered_map<std::string, int>& keypoint_counts,
    std::vector<MatchRecord>& out_matches
) {
    out_matches.clear();

    std::ifstream in(filepath);
    if (!in.is_open()) {
        std::cerr << "[TsvIO] Failed to open matches file for reading: " << filepath << std::endl;
        return false;
    }

    // Χαρτογράφηση (query_id, target_id) -> θέση στο expected_pairs
    std::unordered_map<std::string, std::size_t> pair_to_slot;
    pair_to_slot.reserve(expected_pairs.size());
    for (std::size_t i = 0; i < expected_pairs.size(); ++i) {
        const std::string key = makePairKey(expected_pairs[i].query_id, expected_pairs[i].target_id);
        auto [it, inserted] = pair_to_slot.emplace(key, i);
        if (!inserted) {
            std::cerr << "[TsvIO] Duplicate pair in expected_pairs: "
                      << expected_pairs[i].query_id << " -> " << expected_pairs[i].target_id << std::endl;
            return false;
        }
    }

    out_matches.resize(expected_pairs.size());
    std::vector<bool> seen(expected_pairs.size(), false);
    std::size_t seen_count = 0;

    std::string line;
    std::size_t line_no = 0;
    while (std::getline(in, line)) {
        ++line_no;
        stripCR(line);
        if (line.empty()) continue;

        auto fields = splitTab(line);
        if (fields.size() < 4) {
            std::cerr << "[TsvIO] Malformed matches TSV (" << filepath << ") at line " << line_no
                      << ": fewer than 4 fields" << std::endl;
            return false;
        }

        const std::string& q_id = fields[0];
        const std::string& t_id = fields[1];

        auto slot_it = pair_to_slot.find(makePairKey(q_id, t_id));
        if (slot_it == pair_to_slot.end()) {
            std::cerr << "[TsvIO] Unknown pair in " << filepath << " at line " << line_no
                      << ": (" << q_id << ", " << t_id << ")" << std::endl;
            return false;
        }

        const std::size_t slot = slot_it->second;
        if (seen[slot]) {
            std::cerr << "[TsvIO] Duplicate pair in " << filepath << " at line " << line_no
                      << ": (" << q_id << ", " << t_id << ")" << std::endl;
            return false;
        }

        int K = 0;
        double ms = 0.0;
        if (!parseIntStrict(fields[2], K) || K < 0 || !parseDoubleStrict(fields[3], ms) || ms < 0.0) {
            std::cerr << "[TsvIO] Invalid K or ms in " << filepath << " at line " << line_no << std::endl;
            return false;
        }

        const std::size_t expected_fields = 4 + 2 * static_cast<std::size_t>(K);
        if (fields.size() != expected_fields) {
            std::cerr << "[TsvIO] Field count mismatch in " << filepath << " at line " << line_no
                      << ": expected " << expected_fields << ", got " << fields.size() << std::endl;
            return false;
        }

        auto q_kp_it = keypoint_counts.find(q_id);
        auto t_kp_it = keypoint_counts.find(t_id);
        if (q_kp_it == keypoint_counts.end() || t_kp_it == keypoint_counts.end()) {
            std::cerr << "[TsvIO] Unknown image_id in keypoint_counts at line " << line_no
                      << ": (" << q_id << ", " << t_id << ")" << std::endl;
            return false;
        }
        const int max_q = q_kp_it->second;
        const int max_t = t_kp_it->second;

        MatchRecord rec;
        rec.query_id = q_id;
        rec.target_id = t_id;
        rec.match_ms = ms;
        rec.index_pairs.reserve(static_cast<std::size_t>(K));

        for (int k = 0; k < K; ++k) {
            int qi = -1, ti = -1;
            const std::size_t base = 4 + 2 * static_cast<std::size_t>(k);
            if (!parseIntStrict(fields[base], qi) || !parseIntStrict(fields[base + 1], ti)) {
                std::cerr << "[TsvIO] Non-integer keypoint index in " << filepath
                          << " at line " << line_no << std::endl;
                return false;
            }
            if (qi < 0 || qi >= max_q || ti < 0 || ti >= max_t) {
                std::cerr << "[TsvIO] Keypoint index out of bounds in " << filepath
                          << " at line " << line_no
                          << ": (" << qi << "/" << max_q << ", " << ti << "/" << max_t << ")" << std::endl;
                return false;
            }
            rec.index_pairs.emplace_back(qi, ti);
        }

        out_matches[slot] = std::move(rec);
        seen[slot] = true;
        ++seen_count;
    }

    if (seen_count != expected_pairs.size()) {
        std::cerr << "[TsvIO] Incomplete matches file (" << filepath << "): expected "
                  << expected_pairs.size() << " pairs, found " << seen_count << std::endl;
        return false;
    }

    return true;
}

bool writeRetrievalResultsTsv(
    const std::string& filepath,
    const std::vector<VerificationResults>& results
) {
    std::ofstream out(filepath);
    if (!out.is_open()) {
        std::cerr << "[TsvIO] Failed to open retrieval results file for writing: " << filepath << std::endl;
        return false;
    }
    out.imbue(std::locale::classic());

    for (const auto& vr : results) {
        const std::string q_id = vr.query_id.empty() ? (vr.sequence_id + "/1") : vr.query_id;
        for (const auto& cand : vr.rerankedCandidates) {
            const int valid_flag = cand.validHomography ? 1 : 0;
            const int out_inliers = cand.validHomography ? cand.inliers : 0;
            const std::string med_str =
                (cand.validHomography && cand.medianError >= 0.0 && std::isfinite(cand.medianError))
                    ? formatDouble(cand.medianError)
                    : "NA";

            out << q_id << '\t'
                << cand.image_id << '\t'
                << cand.rankBefore << '\t'
                << cand.rankAfter << '\t'
                << cand.matches << '\t'
                << valid_flag << '\t'
                << out_inliers << '\t'
                << med_str << '\n';
        }
    }
    return out.good();
}

bool writeFixedResultsTsv(
    const std::string& filepath,
    const std::vector<FixedPairResult>& results
) {
    std::ofstream out(filepath);
    if (!out.is_open()) {
        std::cerr << "[TsvIO] Failed to open fixed results file for writing: " << filepath << std::endl;
        return false;
    }
    out.imbue(std::locale::classic());

    for (const auto& r : results) {
        const int valid_flag = r.validHomography ? 1 : 0;
        const int out_inliers = r.validHomography ? r.inliers : 0;
        const int success_flag = (r.validHomography && r.hasCornerError && r.accurateAt5) ? 1 : 0;

        const std::string gt_frac_str =
            (r.numMatches > 0 && r.hasGtMatchFraction) ? formatDouble(r.gtMatchFraction) : "NA";
        const std::string est_frac_str =
            (r.numMatches > 0 && r.validHomography && r.hasEstMatchFraction)
                ? formatDouble(r.estMatchFraction)
                : "NA";
        const std::string corner_str =
            (r.validHomography && r.hasCornerError) ? formatDouble(r.cornerError) : "NA";

        out << r.query_id << '\t'
            << r.target_id << '\t'
            << r.numMatches << '\t'
            << r.gtMatches << '\t'
            << gt_frac_str << '\t'
            << out_inliers << '\t'
            << est_frac_str << '\t'
            << valid_flag << '\t'
            << corner_str << '\t'
            << success_flag << '\t'
            << formatDouble(r.matchingTimeMs) << '\t'
            << formatDouble(r.ransacTimeMs) << '\n';
    }
    return out.good();
}

bool writeQueriesTsv(
    const std::string& filepath,
    const std::vector<std::pair<std::string, std::vector<VerificationResults>>>& matcher_results
) {
    std::ofstream out(filepath);
    if (!out.is_open()) {
        std::cerr << "[TsvIO] Failed to open queries file for writing: " << filepath << std::endl;
        return false;
    }
    out.imbue(std::locale::classic());

    for (const auto& entry : matcher_results) {
        const std::string& matcher_name = entry.first;
        const auto& results = entry.second;
        for (const auto& vr : results) {
            const std::string q_id = vr.query_id.empty() ? (vr.sequence_id + "/1") : vr.query_id;
            const double total_ms = vr.retrievalTimeElapsed + vr.pureMatchingTimeElapsed + vr.ransacTimeElapsed;

            out << q_id << '\t'
                << matcher_name << '\t'
                << vr.resultsCount << '\t'
                << formatDouble(vr.OriginalRecallAtC) << '\t'
                << formatDouble(vr.annOverlapC) << '\t'
                << formatDouble(vr.OriginalRecallAt5) << '\t'
                << formatDouble(vr.OriginalRecallAt10) << '\t'
                << formatDouble(vr.OriginalAPAt10) << '\t'
                << formatDouble(vr.RerankedRecallAt5) << '\t'
                << formatDouble(vr.RerankedRecallAt10) << '\t'
                << formatDouble(vr.RerankedAPAt10) << '\t'
                << formatDouble(vr.retrievalTimeElapsed) << '\t'
                << formatDouble(vr.pureMatchingTimeElapsed) << '\t'
                << formatDouble(vr.ransacTimeElapsed) << '\t'
                << formatDouble(total_ms) << '\n';
        }
    }
    return out.good();
}

bool writeFixedSummaryTsv(
    const std::string& filepath,
    const std::string& split_name,
    const std::vector<std::pair<std::string, std::vector<FixedPairResult>>>& matcher_results
) {
    std::ofstream out(filepath);
    if (!out.is_open()) {
        std::cerr << "[TsvIO] Failed to open summary-fixed file for writing: " << filepath << std::endl;
        return false;
    }
    out.imbue(std::locale::classic());

    for (const auto& entry : matcher_results) {
        const std::string& matcher_name = entry.first;
        const auto& results = entry.second;

        double sum_gt_frac = 0.0;
        std::size_t cnt_gt_frac = 0;
        double sum_est_frac = 0.0;
        std::size_t cnt_est_frac = 0;
        double sum_corner = 0.0;
        std::size_t cnt_corner = 0;
        std::size_t cnt_success = 0;

        for (const auto& r : results) {
            if (r.numMatches > 0 && r.hasGtMatchFraction && std::isfinite(r.gtMatchFraction)) {
                sum_gt_frac += r.gtMatchFraction;
                ++cnt_gt_frac;
            }
            if (r.numMatches > 0 && r.validHomography && r.hasEstMatchFraction && std::isfinite(r.estMatchFraction)) {
                sum_est_frac += r.estMatchFraction;
                ++cnt_est_frac;
            }
            if (r.validHomography && r.hasCornerError && std::isfinite(r.cornerError)) {
                sum_corner += r.cornerError;
                ++cnt_corner;
            }
            if (r.validHomography && r.hasCornerError && r.accurateAt5) {
                ++cnt_success;
            }
        }

        const std::string mean_gt_str = (cnt_gt_frac > 0) ? formatDouble(sum_gt_frac / cnt_gt_frac) : "NA";
        const std::string mean_est_str = (cnt_est_frac > 0) ? formatDouble(sum_est_frac / cnt_est_frac) : "NA";
        const std::string mean_corner_str = (cnt_corner > 0) ? formatDouble(sum_corner / cnt_corner) : "NA";
        const std::string success_rate_str =
            !results.empty() ? formatDouble(static_cast<double>(cnt_success) / static_cast<double>(results.size())) : "NA";

        out << split_name << '\t'
            << matcher_name << '\t'
            << mean_gt_str << '\t'
            << mean_est_str << '\t'
            << mean_corner_str << '\t'
            << success_rate_str << '\n';
    }
    return out.good();
}

bool writeRetrievalSummaryTsv(
    const std::string& filepath,
    const RetrievalSummaryConfig& config,
    const std::vector<std::pair<std::string, std::vector<VerificationResults>>>& matcher_results
) {
    std::ofstream out(filepath);
    if (!out.is_open()) {
        std::cerr << "[TsvIO] Failed to open retrieval summary file for writing: " << filepath << std::endl;
        return false;
    }
    out.imbue(std::locale::classic());

    for (const auto& entry : matcher_results) {
        const std::string& matcher_name = entry.first;
        const auto& results = entry.second;
        const double n = static_cast<double>(results.size());

        double sum_r5_b = 0.0, sum_r10_b = 0.0, sum_ap10_b = 0.0;
        double sum_r5_a = 0.0, sum_r10_a = 0.0, sum_ap10_a = 0.0;
        double sum_rc = 0.0, sum_ov = 0.0;
        double sum_search = 0.0, sum_match = 0.0, sum_verify = 0.0, sum_total = 0.0;
        int fewer_than_C = 0;

        for (const auto& vr : results) {
            sum_r5_b += vr.OriginalRecallAt5;
            sum_r10_b += vr.OriginalRecallAt10;
            sum_ap10_b += vr.OriginalAPAt10;
            sum_r5_a += vr.RerankedRecallAt5;
            sum_r10_a += vr.RerankedRecallAt10;
            sum_ap10_a += vr.RerankedAPAt10;
            sum_rc += vr.OriginalRecallAtC;
            sum_ov += vr.annOverlapC;
            sum_search += vr.retrievalTimeElapsed;
            sum_match += vr.pureMatchingTimeElapsed;
            sum_verify += vr.ransacTimeElapsed;
            sum_total += (vr.retrievalTimeElapsed + vr.pureMatchingTimeElapsed + vr.ransacTimeElapsed);
            if (vr.resultsCount < config.C) {
                ++fewer_than_C;
            }
        }

        auto avg = [n](double s) -> std::string {
            return (n > 0.0) ? formatDouble(s / n) : "NA";
        };

        out << config.split << '\t'
            << config.D << '\t'
            << config.index_name << '\t'
            << config.representation << '\t'
            << matcher_name << '\t'
            << avg(sum_r5_b) << '\t'
            << avg(sum_r10_b) << '\t'
            << avg(sum_ap10_b) << '\t'
            << avg(sum_r5_a) << '\t'
            << avg(sum_r10_a) << '\t'
            << avg(sum_ap10_a) << '\t'
            << avg(sum_rc) << '\t'
            << avg(sum_ov) << '\t'
            << fewer_than_C << '\t'
            << avg(sum_search) << '\t'
            << avg(sum_match) << '\t'
            << avg(sum_verify) << '\t'
            << avg(sum_total) << '\n';
    }
    return out.good();
}

} // namespace TsvIO