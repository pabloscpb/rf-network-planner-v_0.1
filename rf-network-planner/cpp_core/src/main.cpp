#include "planner.hpp"
#include <iostream>
int main(int argc,char** argv) {
    if(argc!=3){std::cerr<<"Usage: rf_planner <scenario.json> <output_dir>\n";return 2;}
    try { rf::write_coverage(rf::load_scenario(argv[1]),argv[2]); }
    catch(const std::exception& e){std::cerr<<"Error: "<<e.what()<<"\n";return 1;} return 0;
}
