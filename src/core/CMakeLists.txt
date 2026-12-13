add_library(eurosim_core
    input_error.cpp
    match.cpp
    rng.cpp)
target_include_directories(eurosim_core PUBLIC include)
target_link_libraries(eurosim_core PRIVATE eurosim_warnings)
