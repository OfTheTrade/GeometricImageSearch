# geometricimagesearch part_two
## Creators 
- Αλέξιος Ορλάνδος 1115202300149
- Μανιαδακης Διονυσιος 1115202300111\
Repository: https://github.com/OfTheTrade/GeometricImageSearch/tree/part_two

## Compilation/Execution Instructions:
In build/:\
-To compile the main program: Execute "make"\
-To run the main program: Execute "./verify -exampleparameter example_value ...". To see needed input consult the bellow paragraph, as well as the main branches readme.md\
-To clean compilation files: Execute "make clean"

In root/:\
-To run cmake: Execute "make" or "make run_cmake"\
-To clean entire build directory: Execute "make clean"

## Parameters
For old parameters, see the main branches readme.md.\
New parameters (These have default values and are not necessary inputs to run the program):\
-C <int>: Ammount of candidate images. Default value: 50. Must be >=10\
-rho <double>: Lowe limit. Default value: 0.8\
-tau <double>: Reprojection threshold in pixels. Default value: 3\
-T <int>: Max RANSAC executions. Default value: 2000\
-p <double>: Preffered probability. Default value: 0.99\
-adaptive <0|1>: Adjustible test limit. Default value: 1

Note: kclusters <int> now has no default value and needs to be defined if either of the IVF methods are used!\

Note: Order of input is not important. If a Search Method Specific Parameter of a search method not used is input, it will be accepted but left unused. General Parameters cannot be input more then once, but Search Method Specific Parameters can, in which case each time it is input it will overwrite it's previous value. Search Method Specific Parameters of the same name share their value across all variants.

## Dependancies:
gxx\
cmake\
opencv 

## File Descriptions:
Most header/implementation combos contain one class definition, with one method used to fill that class with data.\
To see about files unchanged from part 1, see the main brances readme.md. For changed files:\
-parameters.hpp/cpp: Now also checks for and stores the extra parameters into the "Parameters struct. -kclusters now has no default value, so if and IVF type search is chosen, -klusters becomes a necessary parameter.\
-vectorizer.hpp/cpp: Previously, only the descriptors where stored by the "vectorizeImage" function. Now, each images keypoint data as well as it's pixel width and height are also extracted and stored into a new "SiftData" struct (defined in siftdata.h) and returned along with the usual descriptor vector.\
-database.hpp/cpp": Previously, it only contained the descriptor data for the query and record images. Now, it also stores "SiftData" for those two types of images (seperately, like with the descriptors) in unordered maps. Two extra methods are also added, to querry those two maps to find the "SiftData" of a specific image by it's image or sequance id respectively (for record and query images).\
-search.cpp -> verify.cpp (renamed): Modified to execute the new steps of the pipeline. The result of the chosen search method are run through sift matching, the ransac is executed, and only then are the results printed. The results naturally have more benchmark variables to print from the verification procedure.

For new files:\
-siftdata.hpp: Contains a struct containing the keypoints, as well as the pixel height and width of an image. Used primarily during vectorisation and insertion into the database to store that data.\
-verification.hpp: A collection of structs and a method, containing the results of the feature matching procedute. "PointMatch" contains the correspondance data between two points (one of a query image and one of a record image), "ImageMatch" is a collection of all "PointMatch" structs belonging to an image (between itself and the query image it was a search result of), and "QueryCorrespondance" contains all "PointMatch" structs belonging to images of a query (aka the images that resulted from the initial search). RunVerifiation() is run with parameters the totality of the correspondance data, the parameters and the dataset (the split of image file types). It executes the RANSAC and reranking of the images. The result is a vector of "VerificationResult", containing the reranked order and other benchmark variables for each query.\
-featurematching.hpp/cpp: Used to computed the CorrespondanceData of the database. The method "runMatching" takes the results of the search method, the parameters, and the database as parameters, fills out the vector of "QueryCorrespondance" of the struct itself and output a boolean value of success or failure.\
-homography.hpp/cpp: Contains the homography estimation function used by the RANSAC. The helper function "computeTranform" takes the point of an image, query or record, calculates the mean of all points and transforms them so that the center is at (0,0) and the average distance from it is sqrt(2). It outputs both the modified points and the transformation matrix that was used. "estimateHomographyDLT" runs this on both the query and record points, and from the resulting normalised points constructs the matrix "matrix_a" (DLT). The equasion 'A*h=0' is then solved using cv::SVD, the results (h) are shaped into a 3x3 matrix, denormalised back to pixel coordinates, checked to see that it has finite values, is not singular, not empty nor malformed, and then scaled by the (inverse of the) value of that matrix at (2,2), or by the matrixes frobeneus norm if that value not finite or close to 0. The 3x3 matrix (h) is returned as the homography.\
-ransac.hpp/cpp: Implements the RANSAC homography estimation and refit procedure. Defines the "RansacOutput" struct (storing validity status, the 3x3 CV_64F homography matrix H, final inlier count, median reprojection error, and inlier indices) and the "runRANSAC" function. In each iteration, "runRANSAC" samples 4 distinct point matches without replacement using a shared mt19937 RNG, rejects geometrically degenerate configurations in both images via "isDegenerateQuad" (checking for duplicate points, collinear triplets via 2D cross-product triangle areas, and near-degenerate quads), estimates H using "estimateHomographyDLT", and validates numerical stability via "isValidHomographyMatrix" (checking finiteness, determinant, and SVD condition number). Hypotheses are scored by inlier count (reprojection error < tau) and tie-broken by median reprojection error (computed in O(m) via std::nth_element), optionally adjusting the iteration cap dynamically when adaptive stopping is enabled (with special handling for w_hat in {0, 1}). After the sampling loop, a final refit is performed on all inliers of the best hypothesis (falling back to the best sample homography if refit degrades), and final inliers and median error are recomputed across all M matches.\
-evaluator.cpp: Implements "RunVerification::runVerification" (declared in verification.hpp) to orchestrate RANSAC verification, candidate reranking, and evaluation across all queries. Using a single mt19937 generator initialized with "-seed", it runs "runRANSAC" on every candidate in Top_C(Q), computes the initial "Before-*" retrieval metrics (Recall@5, Recall@10, AP@10), and reranks candidates by descending final inliers, ascending median reprojection error, and ascending original retrieval rank (assigning 0 inliers and "NA" median error when no valid homography is produced). It measures verification and total query execution times in milliseconds (excluding disk I/O) and evaluates homography accuracy on relevant HPatches pairs (images 2 to 6) within Top_C(Q) against ground-truth homographies (H_1_j) by computing the mean 4-corner reprojection error in pixels (tracking valid homographies and accurate homographies with corner error < 5px).

## Note for Vocabulary Caching
Vocabulary Caching is turned off by default, as to not mess up any automated tests. To enable for the vocabulary, change the global variable "USE_VOCABULART_CACHE" in verify.cpp. When the vocabulary training is successfuly run, the results will stored in a file called "vocabulary_cache.xml". If this is turned on, make sure to delete "vocabulary_cache.xml" if any parameters affecting the kmeans, like -K, -S, -seed or the splitfile are changed between executions, or else the results will be incorrect for the parameters given. 

## For modified files
-include/parameters.hpp & source/parameter.cpp: Extended CLI argument parsing and the "Parameters" class to support Part 2 geometric verification options ("-C" with validation C >= 10, "-rho", "-tau", "-T", "-p", and "-adaptive").
-include/searchmethod.hpp & search method implementations (exact, lsh, hypercube, ivfflat, ivfpq): Generalized candidate retrieval from a fixed Top-10 to Top-C ("parameters.C", default 50), populating "SearchResult::topCPhotoIds" with up to C candidate image IDs (or fewer when an approximate method returns fewer than C results) for downstream SIFT matching and RANSAC reranking.
-program/search.cpp: Updated the main execution pipeline to pass the Top-C BoVW search results into SIFT feature matching ("FeatureMatcher::runMatching") and geometric verification ("RunVerification::runVerification") to build the "verify" executable. Replaced the Part 1 output writer with the Part 2 output format, outputting per-query candidate counts, top-10 rankings before and after reranking, inlier counts, median reprojection errors ("NA" when invalid), per-query and mean retrieval metrics ("MeanBefore*", "MeanAfter*"), average candidate/verification/total timings in milliseconds, and overall homography accuracy metrics ("ValidHomographyRate", "AccurateHomographyRate5px", "MeanCornerErrorPx").

## Search Methods
1. Exhaustive Search (-exact)
Description: Sequentially computes the Euclidean distance between the query vector and every vector in the database, returning the 10 nearest neighbors.
Role: Serves as the ground-truth baseline to evaluate retrieval accuracy and runtime performance across all approximate methods.

2. Locality Sensitive Hashing (-lsh)
Parameters: -k <int> (number of hash functions), -L <int> (number of hash tables), -w <double> (projection window width).
Description: Uses $p$-stable distributions to project high-dimensional vectors onto random lines and assigns them into $L$ hash tables. During querying, it exhaustively evaluates only candidate points that fall into the same buckets as the query in at least one table.

3. Random Projection to Hypercube (-hypercube)
Parameters: -kproj <int> (projection dimension $d'$), -w <double> (window width), -M <int> (maximum candidate points to check), -probes <int> (maximum vertices to visit).
Description: Projects database vectors onto the $2^{d'}$ vertices of a binary hypercube. Search starts at the query's projected vertex and traverses neighboring vertices in increasing Hamming distance order, stopping once probes vertices or M candidate points have been inspected.

4. Inverted File Flat (-ivfflat)
Parameters: -kclusters <int> (number of coarse quantization clusters), -nprobe <int> (number of centroids to inspect).
Description: Partitions the database vector space into clusters via k-means and stores records in inverted lists per cluster. At query time, it locates the nprobe nearest cluster centroids and computes exact distances only for the vectors contained within those lists.

5. Inverted File Product Quantization (-ivfpq)
Parameters: -kclusters <int> (number of coarse clusters), -nprobe <int> (clusters to inspect), -M <int> (number of sub-vectors), -nbits <int> (bits per subspace / codebook size $2^{nbits}$).
Description: Applies coarse quantization to the database vectors and computes residual vectors ($r = x - c$). Residuals are split into $M$ sub-vectors and quantized using independent codebooks. Querying across the nprobe nearest coarse clusters is accelerated via Asymmetric Distance Computation (ADC) using precomputed Look-Up Tables (LUT).

## Key Design & Implementation Choices

* **Feature Vector Normalization:** Raw visual-word histograms are normalized to unit norm ($L_2$ / $L_1$) so image representations remain invariant to the total number of detected SIFT keypoints across varying image resolutions.
* **Asymmetric Distance Computation (ADC) on Residuals:** For IVF-PQ, codebooks are trained on coarse centroid residuals ($r = x - c$) rather than raw vectors, reducing quantization error. Distances are computed asymmetrically using precalculated Look-Up Tables (LUT) of size $M \times 2^{nbits}$, enabling $O(M)$ lookups per candidate without decompression.
* **Memory-Efficient Quantized Storage:** Quantized residual assignments are stored as compact `uint8_t` vectors ($M$ bytes per database entry in inverted lists), minimizing index memory footprint.
* **Robust Distractor Loading:** When parsing MIRFlickr-25K distractors, images that yield zero SIFT descriptors are automatically discarded and substituted by subsequent numbered images until exactly $D$ valid vectors populate the index.
* **Vocabulary Caching:** Supports optional serializing/deserializing of visual words via `vocabulary_cache.xml` to avoid redundant k-means re-clustering during iterative query benchmarking.