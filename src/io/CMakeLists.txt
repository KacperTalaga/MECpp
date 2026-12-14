add_library(eurosim_io
    csv.cpp
    teams_reader.cpp
    results_reader.cpp
    config_reader.cpp)
target_include_directories(eurosim_io PUBLIC include PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(eurosim_io
    PUBLIC eurosim_core
    PRIVATE eurosim_warnings)
