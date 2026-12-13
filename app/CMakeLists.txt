# eurosim_app_lib holds everything except main(), so it can be tested.
# TODO(osoba-c): add app.cpp (runApp) and the eurosim executable (main.cpp) once the
# io, model and tournament modules are available (plan C6).
add_library(eurosim_app_lib
    cli.cpp)
target_include_directories(eurosim_app_lib PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(eurosim_app_lib
    PUBLIC CLI11::CLI11
    PRIVATE eurosim_warnings)
