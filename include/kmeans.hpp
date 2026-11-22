#pragma once

#include <vector>

enum class Variant {
    ATOMIC,        
    CRITICAL,      
    LOCAL_REDUCE,  
    NO_SYNC        
};

enum class Init {
    RANDOM,  
    KPP      
};

enum class Schedule {
    STATIC,
    DYNAMIC
};

struct Config {
    int n = 0;                 
    int d = 0;                 
    int k = 0;                 
    int max_iter = 300;        
    int threads = 1;           
    double tol = 1e-8;         
    Init init = Init::KPP;
    Variant variant = Variant::LOCAL_REDUCE;
    Schedule sched = Schedule::STATIC;
    int chunk = 0;             
    unsigned seed = 42;       
};

struct Result {
    std::vector<double> centroids;  
    std::vector<int> labels;        
    double inertia = 0;
    int iters = 0;                  

    double t_init = 0;     
    double t_io = 0;       
    double t_assign = 0;   
    double t_update = 0;   
    double t_compute = 0;  
    double t_total = 0;    
};

Result kmeans_seq(const double* X, const Config& cfg, const double* init_centroids);

Result kmeans_omp(const double* X, const Config& cfg, const double* init_centroids);

void init_random(const double* X, int n, int d, int k, unsigned seed, double* out);  // src/init.cpp
void init_kpp(const double* X, int n, int d, int k, unsigned seed, double* out,
              int threads = 1);  // src/init.cpp (threads > 1 neu song song hoa D^2)

void gen_blobs(double* X, int* true_label, int n, int d, int k, double sigma, unsigned seed);  // src/data_gen.cpp