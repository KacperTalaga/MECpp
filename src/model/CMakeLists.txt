add_library(eurosim_model
    model_params.cpp
    strength.cpp
    penalty_shootout_model.cpp
    poisson_match_model.cpp
    quarter_hour_match_model.cpp
    elo_rating_updater.cpp)
target_include_directories(eurosim_model PUBLIC include)
target_link_libraries(eurosim_model
    PUBLIC eurosim_core
    PRIVATE eurosim_warnings)
