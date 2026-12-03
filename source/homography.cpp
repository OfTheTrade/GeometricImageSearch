#include "../include/homography.hpp"

#include <cmath>
#include <cstddef>

// Helper to calculate the normalisation tranform vector for an image
bool computeTransform(const std::vector<PointMatch>& pointMatches, bool IsQuery, std::vector<cv::Point2d>& normalised_points, cv::Mat& normalisation_transform){

    // Fail if less then 4 point matches
    if (pointMatches.size() < 4) return false;

    // Try to find the mean of x and y among all points

    const int match_count = static_cast<int>(pointMatches.size());
    const double point_count = static_cast<double>(match_count);
    
    double sum_x = 0.0;
    double sum_y = 0.0;

    // Find the sum of the x and y of all points
    for (int match_index = 0; match_index < match_count; match_index++){
        const std::size_t point_index = static_cast<std::size_t>(match_index);
        const cv::Point2f& point_refference = IsQuery ? pointMatches[point_index].queryPoint : pointMatches[point_index].candidatePoint;

        const double x = static_cast<double>(point_refference.x);
        const double y = static_cast<double>(point_refference.y);

        if (!std::isfinite(x) || !std::isfinite(y)) return false;

        sum_x += x;
        sum_y += y;
    }

    // Calculate the means of x and y using the sums and the count
    const double mean_x = sum_x / point_count;
    const double mean_y = sum_y / point_count;

    // Fail if a mean is undefined
    if (!std::isfinite(mean_x) || !std::isfinite(mean_y)) return false;

    // Try to find the average distance from the mean point (mean_x, mean_y) among all points

    double sum_dist = 0.0;

    for(int match_index = 0; match_index < match_count; match_index++){
        const std::size_t point_index = static_cast<size_t>(match_index);
        const cv::Point2f& point_refference = IsQuery ? pointMatches[point_index].queryPoint : pointMatches[point_index].candidatePoint;

        const double dx = static_cast<double>(point_refference.x) - mean_x;
        const double dy = static_cast<double>(point_refference.y) - mean_y;
        const double dist = std::sqrt(dx*dx + dy*dy);

        if (!std::isfinite(dist)) return false;

        sum_dist += dist;
    }

    // Calculate the average distance using the sum and count
    const double avg_dist = sum_dist / point_count;

    if (!std::isfinite(avg_dist) || avg_dist < 1e-12) return false;

    const double scale = std::sqrt(2.0) / avg_dist;
    if (!std::isfinite(scale) || scale <= 0.0) {
        return false;
    }

    // Construct transform vector so that mean becomes sqrt(2)
    normalisation_transform = cv::Mat::zeros(3,3, CV_64F);
    normalisation_transform.at<double>(0,0) = scale;
    normalisation_transform.at<double>(0,2) = -scale * mean_x;
    normalisation_transform.at<double>(1,1) = scale;
    normalisation_transform.at<double>(1,2) = -scale * mean_y;
    normalisation_transform.at<double>(2,2) = 1.0;

    // Transform all points into the normalised coordinates

    normalised_points.clear();
    normalised_points.reserve(static_cast<size_t>(match_count));

    // Transform each of the points coordinates
    for(int match_index = 0; match_index < match_count; match_index++){
        const std::size_t point_index = static_cast<size_t>(match_index);
        const cv::Point2f& point_refference = IsQuery ? pointMatches[point_index].queryPoint : pointMatches[point_index].candidatePoint;

        // Subtract the mean and multoply by the scale
        const double nx = scale * (static_cast<double>(point_refference.x) - mean_x);
        const double ny = scale * (static_cast<double>(point_refference.y) - mean_y);

        if (!std::isfinite(nx) || !std::isfinite(ny)) return false;

        normalised_points.push_back(cv::Point2d(nx, ny));
    }

    return true;
}

bool estimateHomographyDLT(const std::vector<PointMatch>& pointMatches, cv::Mat& H){
    // Cannot be executed with less then 4 matches
    if (pointMatches.size() < 4) return false;

    // Calculate normalisation transforms for query image matches and record image matches
    cv::Mat q_transform;
    cv::Mat r_transform;
    std::vector<cv::Point2d> q_points;
    std::vector<cv::Point2d> r_points;

    if (!computeTransform(pointMatches, true, q_points, q_transform)) return false;
    if (!computeTransform(pointMatches, false, r_points, r_transform)) return false;

    // Create the A * h = 0 equasion
    // CV_64F to avoid floating point errors
    const int match_count = static_cast<int>(pointMatches.size());
    cv::Mat a_matrix = cv::Mat::zeros(2 * match_count, 9, CV_64F);

    for(int match_index = 0; match_index < match_count; match_index++){
        const std::size_t point_index = static_cast<size_t>(match_index);

        // Normalised query 
        const double u = q_points[point_index].x;
        const double v = q_points[point_index].y;

        // Normalised record/candidate
        const double uPrime = r_points[point_index].x;
        const double vPrime = r_points[point_index].y;

        // First DLT equasation row for this index
        const int row0 = 2 * static_cast<int>(point_index);
        a_matrix.at<double>(row0, 0) = -u;
        a_matrix.at<double>(row0, 1) = -v;
        a_matrix.at<double>(row0, 2) = -1.0;
        a_matrix.at<double>(row0, 6) = u * uPrime;
        a_matrix.at<double>(row0, 7) = v * uPrime;
        a_matrix.at<double>(row0, 8) = uPrime;

        // Second DLT equasation row for this index
        const int row1 = 2 * static_cast<int>(point_index) + 1;
        a_matrix.at<double>(row1, 3) = -u;
        a_matrix.at<double>(row1, 4) = -v;
        a_matrix.at<double>(row1, 5) = -1.0;
        a_matrix.at<double>(row1, 6) = u * vPrime;
        a_matrix.at<double>(row1, 7) = v * vPrime;
        a_matrix.at<double>(row1, 8) = vPrime;
    }

    // Solve the A * h = 0 equasion using opencv
    cv::Mat singular_values;
    cv::Mat left_singular_vectors;
    cv::Mat right_singular_transpose;
    const int svd_flags = (a_matrix.rows < 9)
        ? (cv::SVD::FULL_UV | cv::SVD::MODIFY_A)
        : cv::SVD::MODIFY_A;
    cv::SVD::compute(a_matrix, singular_values, left_singular_vectors, right_singular_transpose, svd_flags);

    // Fail if the result is empty or malformed. cv::SVD::FULL_UV should prevent this
    if (right_singular_transpose.empty() 
        || right_singular_transpose.rows < 9 
        || right_singular_transpose.cols < 9 
        || right_singular_transpose.type() != CV_64F
    ) return false;

    // Move the ninth row into a 3x3 matrix
    cv::Mat normalised_homography(3, 3, CV_64F);
    for(int row = 0; row < 3; row++){
        for(int col = 0; col < 3; col++){
            normalised_homography.at<double>(row, col) = right_singular_transpose.at<double>(8, 3 * row + col);
        }
    }

    // Create the inverse of the record transform
    cv::Mat r_transform_inverse;
    const double r_determinant = cv::determinant(r_transform);
    cv::invert(r_transform, r_transform_inverse);
    // Fail if r_transform is singular or near singular
    if (!std::isfinite(r_determinant)
        || std::fabs(r_determinant) < 1e-12
        || r_transform_inverse.empty()
    ){
        return false;
    }

    cv::Mat denormalised_matrix = r_transform_inverse * normalised_homography * q_transform;

    // Fail if the result is empty or malformed.
    if (denormalised_matrix.empty() 
        || denormalised_matrix.rows != 3
        || denormalised_matrix.cols != 3
        || denormalised_matrix.type() != CV_64F
    ){
        return false;
    }

    // Fail if the denormalised homography contains undefined values
    for (int row = 0; row < 3; row++){
        for (int col = 0; col < 3; col++){
            if (!std::isfinite(denormalised_matrix.at<double>(row, col))) return false;
        }
    }

    // Normalise scale by the value at 2,2 of the denormalised matrix, if the value is defined
    const double bottom_right_value = denormalised_matrix.at<double>(2,2);
    if (std::isfinite(bottom_right_value) && std::fabs(bottom_right_value) > 1e-12){
        denormalised_matrix /= bottom_right_value;
    // If not, fall back to l2 norm
    }else{
        const double frobenius_norm = cv::norm(denormalised_matrix, cv::NORM_L2); 
        // No more fallbacks, fail
        if (!std::isfinite(frobenius_norm) || frobenius_norm < 1e-12){
            return false;
        }
        denormalised_matrix /= frobenius_norm;
    }

    // Fail if the denormalised homography is singular or near singular
    const double denormalised_determinant = cv::determinant(denormalised_matrix);
    if (!std::isfinite(denormalised_determinant) || std::fabs(denormalised_determinant) < 1e-12){
        return false;
    }

    // The homography is complete
    H = denormalised_matrix;
    return true;
}