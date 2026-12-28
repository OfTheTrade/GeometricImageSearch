#ifndef PARAMETERS_H
#define PARAMETERS_H

#include "../include/common.hpp"

#include <string>

// Contains all parameters as they are defined in the original pdf
class Parameters{
    public:

        // ===================================
        //         Command Variable
        // ===================================

        Command command;

        // ===================================
        //          Common Variables
        // ===================================
        // Paths to needed input or output files
        std::string split_path;
        std::string cache_path;
        // Seed for pseudorandomness
        int seed = 1;
        // The device where the calculation should be executed in
        Device device = Device::AUTO;

        // ===================================
        //         Prepare Variables
        // ===================================

        // Paths to required files
        std::string hp_path;
        std::string mir_path;
        
        // K, ammount of centers
        int vocab = 256;
        // Max SWIFT descriptor ammount
        int S = 500;
        // Max image count per batch
        int batch_size = 32;

        // ===================================
        //           Run Variables
        // ===================================

        // "Validation" or "Test"
        Set set;
        // Path to output
        std::string output_path;
        // Type of search execution
        RunMode runMode = RunMode::RETRIEVAL;


        // Verification Variables

        // Lowe limit
        double rho  = 0.8;
        // Reprojection threshold in pixels
        double tau = 3;
        // Max RANSAC executions
        int T = 2000;
        // Preffered probability
        double p = 0.99;
        // Adjustible test limit
        // 1 or 0
        int adaptive = 1;

        // ===================================
        //        Retrieval Variables
        // ===================================

        // MIRFlicker pic ammount
        int D;
        // Ammount of candidate images
        int C = 50;
        // Representation method of images
        Representation representation;
        // The search method picked for this execution
        SearchMethod searchMethod;


        // Search Specific Variables

        struct LSHParameters{
            public:
                // Ammount of h_i functions making up each fragmentation function g
                int k;
                // Ammount of fragmentation matrixes
                int L;
                // Length of the cell on the projection line
                double w;
        };

        struct HypercubeParameters{
            public:
                // Dimension d' of the hypercube
                int kproj;
                // Length of the cell on the projection line
                double w;
                // Maximun number of potential points that are checked
                int M;
                // Maximun number of vertices of the hypercube that are checked
                int probes;
        };

        struct IVFFlat{
            public:
                // Number of clusters in the index
                // to use IVFFlat
                int kclusters;
                // Number of nearest clusters checked during the search
                int nprobe;
        };

        struct IVFPQ{
            public:
                // Number of clusters in the index
                // to use ivfpq
                int kclusters;
                // Number of nearest clusters checked during the search
                int nprobe;
                // Number of subimages of product quantization
                // K/-vocab must be exactly divisible by -M/-m
                int M;
                // Each subspace is clustered into 2^(nbits) clusters
                int nbits;
        };

        LSHParameters lsh;
        HypercubeParameters hypercube;
        IVFFlat ivfflat;
        IVFPQ ivfpq;

        // Parses args and fills out the parameter struct
        // True on success, False on failure
        bool parseArgv(int argc, char* argv[]);
};

#endif


