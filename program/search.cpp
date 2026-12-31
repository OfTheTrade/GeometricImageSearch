#include <opencv2/opencv.hpp>
#include <iostream>

#include "../include/parameters.hpp"
#include "../include/common.hpp"
#include "../include/prepare.hpp"
#include "../include/run.hpp"

int main(int argc, char* argv[]){
    cv::setNumThreads(1);

    // Parse the parameters
    Parameters parameters;
    if (!parameters.parseArgv(argc, argv)){
        return 1;
    }

    // According to the given command run the correct subprogram
    if (parameters.command == Command::PREPARE){
        if (prepare(parameters)) return 0;
        else return 1;
    }else if (parameters.command == Command::RUN){
        if (run(parameters)) return 0;
        else return 1;
    }else{
        std::cout << "'prepare' or 'run' should be specified as the very first parameter" << std::endl;
        return 1;
    }

}