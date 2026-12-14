add_library(eurosim_tournament
    euro24_format.cpp
    standings.cpp
    third_place.cpp
    bracket.cpp
    euro24_tournament.cpp)
target_include_directories(eurosim_tournament PUBLIC include)
target_link_libraries(eurosim_tournament
    PUBLIC eurosim_core
    PRIVATE eurosim_warnings)
