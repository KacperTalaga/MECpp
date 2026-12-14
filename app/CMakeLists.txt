# eurosim_app_lib holds everything except main(), so it can be tested.
# app is the only place that knows the concrete classes of every module (AGENTS.md 2.1).
add_library(eurosim_app_lib
    cli.cpp
    app.cpp)
target_include_directories(eurosim_app_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(eurosim_app_lib
    PUBLIC CLI11::CLI11
    PRIVATE
        eurosim_core
        eurosim_io
        eurosim_model
        eurosim_tournament
        eurosim_montecarlo
        eurosim_report
        eurosim_warnings)

add_executable(eurosim main.cpp)
target_link_libraries(eurosim PRIVATE eurosim_app_lib eurosim_warnings)
