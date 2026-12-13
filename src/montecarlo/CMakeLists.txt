find_package(Threads REQUIRED)

add_library(eurosim_montecarlo
    runner.cpp
    stats.cpp
    timeline.cpp)
target_include_directories(eurosim_montecarlo PUBLIC include)
target_link_libraries(eurosim_montecarlo
    PUBLIC eurosim_core
    PRIVATE eurosim_warnings Threads::Threads)
