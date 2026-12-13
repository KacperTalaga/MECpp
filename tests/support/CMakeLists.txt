add_library(eurosim_test_support
    test_teams.cpp
    scripted_match_simulator.cpp
    fake_tournament.cpp)
target_include_directories(eurosim_test_support PUBLIC include)
target_link_libraries(eurosim_test_support
    PUBLIC eurosim_core
    PRIVATE eurosim_warnings)

eurosim_add_test_suite(support
    support_test.cpp
    LINKS eurosim_test_support)
