add_library(eurosim_report
    console_report.cpp
    csv_report.cpp
    json_report.cpp)
target_include_directories(eurosim_report PUBLIC include)
target_link_libraries(eurosim_report
    PUBLIC eurosim_montecarlo eurosim_core
    PRIVATE eurosim_warnings nlohmann_json::nlohmann_json)
