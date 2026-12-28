#include "../include/parameters.hpp"

#include <iostream>
#include <cstring>
#include <cstdlib>

// Parses args and fills out the parameter struct
// True on success, False on failure
bool Parameters::parseArgv(int argc, char* argv[]){
    // Trivial case
    if (argc < 2){
        std::cerr << "No arguments passed!" << std::endl;
        return false;
    }

    // Always neeeded
    // -split and -cache
    constexpr int basicCount = 2;
    int basicChecklist[basicCount] = {0};

    // Needed in prepare execution
    // -hp and -mir
    constexpr int prepareCount = 2;
    int prepareChecklist[prepareCount] = {0};

    // Needed in run execution
    // -set and -out
    constexpr int runCount = 2;
    int runChecklist[runCount] = {0};

    // Needed in retrieaval run execution
    // -D, -repr and -{search_method}
    constexpr int retrievalCount = 3;
    int retrievalChecklist[retrievalCount] = {0};
    // Every search method specific parameter
    constexpr int lshCount = 3;
    int lshChecklist[lshCount] = {0};
    constexpr int hypercubeCount = 4;
    int hypercubeChecklist[hypercubeCount] = {0};
    constexpr int ivfflatCount = 2;
    int ivfflatChecklist[ivfflatCount] = {0};
    constexpr int ivfpqCount = 4;
    int ivfpqChecklist[ivfpqCount] = {0};

    // Check the first input, then go through the rest of the argv, accepting 
    // correctly formated parameters
    if(std::strcmp(argv[1],"prepare") == 0){
        this->command = Command::PREPARE;

        for (int i = 2; i < argc; ++i){
            if(std::strcmp(argv[i],"-split") == 0 && i + 1 < argc){
                this->split_path = argv[++i];
                basicChecklist[0]++;

            }else if(std::strcmp(argv[i],"-cache") == 0 && i + 1 < argc){
                this->cache_path = argv[++i];
                basicChecklist[1]++;

            }else if(std::strcmp(argv[i],"-hp") == 0 && i + 1 < argc){
                this->hp_path = argv[++i];
                prepareChecklist[0]++;

            }else if(std::strcmp(argv[i],"-mir") == 0 && i + 1 < argc){
                this->mir_path = argv[++i];
                prepareChecklist[1]++;

            }else if(std::strcmp(argv[i],"-S") == 0 && i + 1 < argc){
                this->S = atoi(argv[++i]);

            }else if(std::strcmp(argv[i],"-vocab") == 0 && i + 1 < argc){
                this->vocab = atoi(argv[++i]);

            }else if(std::strcmp(argv[i],"-seed") == 0 && i + 1 < argc){
                this->seed = atoi(argv[++i]);
            
            }else if(std::strcmp(argv[i],"-device") == 0 && i + 1 < argc){
                i++;
                if (std::strcmp(argv[i],"auto") == 0){
                    this->device = Device::AUTO;
                }else if(std::strcmp(argv[i],"cpu") == 0){
                    this->device = Device::CPU;
                }else if(std::strcmp(argv[i],"cuda") == 0){
                    this->device = Device::CUDA;
                }else{
                     std::cerr << "Unrecognised input to -device: accepts 'auto', 'cpu' or 'cuda'." << std::endl;
                     return false;
                }

            }else if(std::strcmp(argv[i],"-batch-size") == 0 && i + 1 < argc){
                this->batch_size = atoi(argv[++i]);
            
            }else{
                std::cerr << "Unrecognised or malformed input." << std::endl;
                return false;
            }
        
        }

    }else if(std::strcmp(argv[1],"run") == 0){
        this->command = Command::RUN;

        for (int i = 2; i < argc; ++i){

            if(std::strcmp(argv[i],"-split") == 0 && i + 1 < argc){
                this->split_path = argv[++i];
                basicChecklist[0]++;

            }else if(std::strcmp(argv[i],"-cache") == 0 && i + 1 < argc){
                this->cache_path = argv[++i];
                basicChecklist[1]++;

            }else if(std::strcmp(argv[i],"-set") == 0 && i + 1 < argc){
                i++;
                if (std::strcmp(argv[i],"validation") == 0){
                    this->set = Set::VALIDATION;
                }else if (std::strcmp(argv[i],"test") == 0){
                    this->set = Set::TEST;
                }else{
                    std::cerr << "Unrecognised input to -set: accepts 'validation' or 'test'." << std::endl;
                     return false;
                }
                runChecklist[0]++;

            }else if(std::strcmp(argv[i],"-out") == 0 && i + 1 < argc){
                this->output_path = argv[++i];
                runChecklist[1]++;

            }else if(std::strcmp(argv[i],"-mode") == 0 && i + 1 < argc){
                i++;
                if (std::strcmp(argv[i],"retrieval") == 0){
                    this->runMode = RunMode::RETRIEVAL;
                }else if (std::strcmp(argv[i],"fixed") == 0){
                    this->runMode = RunMode::FIXED;
                }else{
                    std::cerr << "Unrecognised input to -mode: accepts 'retrieval' or 'fixed'." << std::endl;
                    return false;
                }

            }else if(std::strcmp(argv[i],"-seed") == 0 && i + 1 < argc){
                this->seed = atoi(argv[++i]);
            
            }else if(std::strcmp(argv[i],"-device") == 0 && i + 1 < argc){
                i++;
                if (std::strcmp(argv[i],"auto") == 0){
                    this->device = Device::AUTO;
                }else if(std::strcmp(argv[i],"cpu") == 0){
                    this->device = Device::CPU;
                }else if(std::strcmp(argv[i],"cuda") == 0){
                    this->device = Device::CUDA;
                }else{
                     std::cerr << "Unrecognised input to -device: accepts 'auto', 'cpu' or 'cuda'." << std::endl;
                     return false;
                }

            // Verification
            }else if(std::strcmp(argv[i],"-rho") == 0 && i + 1 < argc){
                double temp = atof(argv[++i]);
                if (temp <= 0 || temp >= 1){
                    std::cerr << "-rho parameter should follow '0 < rho < 1' !" << std::endl;
                    return false;
                }
                this->rho = temp;
            

            }else if(std::strcmp(argv[i],"-tau") == 0 && i + 1 < argc){
                double temp = atof(argv[++i]);
                if (temp <= 0){
                    std::cerr << "-tau parameter should follow 'tau > 0' !" << std::endl;
                    return false;
                }
                this->tau = temp;

            }else if(std::strcmp(argv[i],"-T") == 0 && i + 1 < argc){
                this->T = atoi(argv[++i]);
            
            }else if(std::strcmp(argv[i],"-p") == 0 && i + 1 < argc){
                double temp = atof(argv[++i]);
                if (temp <= 0 || temp >= 1){
                    std::cerr << "-p parameter should follow '0 < p < 1' !" << std::endl;
                    return false;
                }
                this->p = temp;

            }else if(std::strcmp(argv[i],"-adaptive") == 0 && i + 1 < argc){
                i++;
                if (std::strcmp(argv[i],"0") == 0){
                    this->adaptive = 0;
                }else if (std::strcmp(argv[i],"1") == 0){
                    this->adaptive = 1;
                }else{
                    std::cerr << "Unrecognised input to -adaptive: accepts '0' or '1'." << std::endl;
                    return false;
                }
            
            // Retrieval
            }else if(std::strcmp(argv[i],"-D") == 0 && i + 1 < argc){
                this->D = atoi(argv[++i]);
                retrievalChecklist[0]++;

            }else if(std::strcmp(argv[i],"-C") == 0 && i + 1 < argc){
                int temp = atoi(argv[++i]);
                if (temp < 10){
                    std::cerr << "-C parameter should have a value >= 10!" << std::endl;
                    return false;
                }

                this->C = temp;
            
            }else if(std::strcmp(argv[i],"-repr") == 0 && i + 1 < argc){
                i++;
                if (std::strcmp(argv[i],"bovw") == 0){
                    this->representation = Representation::BOVW;
                }else if (std::strcmp(argv[i],"dino") == 0){
                    this->representation = Representation::DINO;
                }else{
                    std::cerr << "Unrecognised input to -repr: accepts 'bovw' or 'dino'." << std::endl;
                    return false;
                }
                retrievalChecklist[1]++;
            
            }else if(std::strcmp(argv[i],"-exact") == 0){
                this->searchMethod = SearchMethod::EXACT;
                retrievalChecklist[2]++;

            }else if(std::strcmp(argv[i],"-lsh") == 0){
                this->searchMethod = SearchMethod::LSH;
                retrievalChecklist[2]++;

            }else if(std::strcmp(argv[i],"-hypercube") == 0){
                this->searchMethod = SearchMethod::HYPERCUBE;
                retrievalChecklist[2]++;

            }else if(std::strcmp(argv[i],"-ivfflat") == 0){
                this->searchMethod = SearchMethod::IVFFLAT;
                retrievalChecklist[2]++;

            }else if(std::strcmp(argv[i],"-ivfpq") == 0){
                this->searchMethod = SearchMethod::IVFPQ;
                retrievalChecklist[2]++;

            }else if(std::strcmp(argv[i],"-k") == 0 && i + 1 < argc){
                int temp = atoi(argv[++i]);
                this->lsh.k = temp;
                this->hypercube.kproj = temp;
                lshChecklist[0]++;
                hypercubeChecklist[0]++;

            }else if(std::strcmp(argv[i],"-L") == 0 && i + 1 < argc){
                this->lsh.L = atoi(argv[++i]);
                lshChecklist[1]++;

            }else if(std::strcmp(argv[i],"-w") == 0 && i + 1 < argc){
                double temp = atof(argv[++i]);
                this->lsh.w = temp;
                this->hypercube.w = temp;
                lshChecklist[2]++;
                hypercubeChecklist[1]++;


            }else if(std::strcmp(argv[i],"-M") == 0 && i + 1 < argc){
                this->hypercube.M = atoi(argv[++i]);
                hypercubeChecklist[2]++;

            }else if(std::strcmp(argv[i],"-probes") == 0 && i + 1 < argc){
                this->hypercube.probes = atoi(argv[++i]);
                hypercubeChecklist[3]++;

            
            }else if(std::strcmp(argv[i],"-kclusters") == 0 && i + 1 < argc){
                int temp = atoi(argv[++i]);
                this->ivfflat.kclusters = temp;
                this->ivfpq.kclusters = temp;
                ivfflatChecklist[0]++;
                ivfpqChecklist[0]++;

            }else if(std::strcmp(argv[i],"-nprobe") == 0 && i + 1 < argc){
                int temp = atoi(argv[++i]);
                this->ivfflat.nprobe = temp;
                this->ivfpq.nprobe = temp;
                ivfflatChecklist[1]++;
                ivfpqChecklist[1]++;

            }else if(std::strcmp(argv[i],"-m") == 0 && i + 1 < argc){
                this->ivfpq.M = atoi(argv[++i]);
                ivfpqChecklist[2]++;

            }else if(std::strcmp(argv[i],"-nbits") == 0 && i + 1 < argc){
                this->ivfpq.nbits = atoi(argv[++i]);
                ivfpqChecklist[3]++;
            }else{
                std::cerr << "Unrecognised or malformed input." << std::endl;
                return false;
            }
        }
    }else{
        std::cerr << "'prepare' or 'run' should be specified as the very first parameter" << std::endl;
        return false;
    }


    // Detect missing crucial parameters
    for (int i = 0; i < basicCount; i++){
        if (basicChecklist[i] != 1){
            std::cerr << "Missing or redundant basic (used in every execution) parameters!" << std::endl;
            return false;
        }
    }

    if (this->command == Command::PREPARE){
        for (int i = 0; i < prepareCount; i++){
            if (prepareChecklist[i] != 1){
                std::cerr << "Missing or redundant prepare specific parameters!" << std::endl;
                return false;
            }
        }
    }else if (this->command == Command::RUN){
        for (int i = 0; i < runCount; i++){
            if (runChecklist[i] != 1){
                std::cerr << "Missing or redundant run specific parameters!" << std::endl;
                return false;
            }
        }

        if (this->runMode == RunMode::RETRIEVAL){
            for (int i = 0; i < retrievalCount; i++){
                if (retrievalChecklist[i] != 1){
                    std::cerr << "Missing or redundant retrieval specific parameters!" << std::endl;
                    return false;
                }
            }

            if (this->searchMethod == SearchMethod::LSH){
                for (int i = 0; i < lshCount; i++){
                    if (lshChecklist[i] != 1){
                        std::cerr << "Missing or redundant lsh specific parameters!" << std::endl;
                        return false;
                    }
                }
            }else if (this->searchMethod == SearchMethod::HYPERCUBE){
                for (int i = 0; i < hypercubeCount; i++){
                    if (hypercubeChecklist[i] != 1){
                        std::cerr << "Missing or redundant hypercube specific parameters!" << std::endl;
                        return false;
                    }
                }
            }else{
                if (this->searchMethod == SearchMethod::IVFFLAT){
                    for (int i = 0; i < ivfflatCount; i++){
                        if (ivfflatChecklist[i] != 1){
                            std::cerr << "Missing or redundant ivfflat specific parameters!" << std::endl;
                            return false;
                        }
                    }

                    if (this->ivfflat.nprobe < 1 || this->ivfflat.kclusters < this->ivfflat.nprobe){
                        std::cerr << "-nprobe and -kclusters parameters should follow '1 <= nprobe <= kclusters' !" << std::endl;
                        return false;
                    } 
                    
                }else if(this->searchMethod == SearchMethod::IVFPQ){
                    for (int i = 0; i < ivfpqCount; i++){
                        if (ivfpqChecklist[i] != 1){
                            std::cerr << "Missing or redundant ivfpq specific parameters!" << std::endl;
                            return false;
                        }
                    }
                    // In IVFPQ, -m must be divide the the search vector perfectly.
                    // For dino, this can be checked here. For BOVW, it's checked when the cache is is read.
                    if (this->ivfpq.M <= 0 || (this->representation == Representation::DINO && 384 % this->ivfpq.M != 0)){
                        std::cerr << "In IVFPQ, -m must be > 0 and specifically when using DINO, divide 384 perfectly!" << std::endl;
                        return false;
                    }

                    if (this->ivfpq.nprobe < 1 || this->ivfpq.kclusters < this->ivfpq.nprobe){
                        std::cerr << "-nprobe and -kclusters parameters should follow '1 <= nprobe <= kclusters' !" << std::endl;
                        return false;
                    } 
                }
            }
        } 
    }

    

    return true;
}
