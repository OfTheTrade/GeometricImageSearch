#include "../include/prepare.hpp"

#include "../include/dataset.hpp"
#include "../include/vocabulary.hpp"


#include <system_error>
#include <filesystem>
#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>

static std::string deviceToString(Device device){
    if (device == Device::CPU) return "cpu";
    else if (device == Device::CUDA) return "cuda";
    else return "auto";
}

bool prepare(Parameters parameters){
    // Make sure the cache directory exists
    std::error_code error_code;
    std::filesystem::create_directories(parameters.cache_path, error_code);
    if (error_code){
        std::cerr << "Failed to create cache directory: (" << parameters.cache_path << ")" << std::endl;
        return false;
    }

    // Store/Check the contents of the splitfile
    Dataset dataset;
    if (!dataset.parseDataset(parameters)){
        return false;
    }

    // Train/Load the vocabulary
    Vocabulary vocabulary;
    if (!vocabulary.train(parameters, dataset)){
        return false;
    }

    const std::string py_cmd =
        "python3 neural.py dino"
        " --cache \"" + parameters.cache_path + "\""
        " --device " + deviceToString(parameters.device) +
        " --batch-size " + std::to_string(parameters.batch_size);

    const int py_ret = std::system(py_cmd.c_str());
    if (py_ret != 0){
        std::cerr << "neural.py dino failed with exit code (" << py_ret << ")" << std::endl;
        return false;
    }

    std::string dino_path = parameters.cache_path + "/dino.f32";
    std::ifstream dino_file(dino_path, std::ios::binary | std::ios::ate);
    if (!dino_file.is_open()){
        std::cerr << "Dino cache file missing or can't be opened" << std::endl;
        return false;
    }

    dino_file.close();
    return true;
}