add_library(eurosim_montecarlo
    stats.cpp)
target_include_directories(eurosim_montecarlo PUBLIC include)
target_link_libraries(eurosim_montecarlo
    PUBLIC eurosim_core
    PRIVATE eurosim_warnings)
