#ifndef COMMON_H
#define COMMON_H

// Enum for the search methods
enum class SearchMethod{
    EXACT,
    LSH,
    HYPERCUBE,
    IVFFLAT,
    IVFPQ
};

// Enum for the sets
enum class Set{
    VALIDATION,
    TEST,
    TRAINING
};

// What kind of execution main is called for
enum class Command{
    PREPARE,
    RUN
};

// If the searchmethods are run before the ransac or not at all
enum class RunMode{
    RETRIEVAL,
    FIXED
};

// The representation that will be used for the search
enum class Representation{
    BOVW,
    DINO
};

// In what device should the computation be done in
enum class Device{
    AUTO,
    CPU,
    CUDA
};

#endif