# Interface target carrying the project-wide warning flags; every module links it.
add_library(eurosim_warnings INTERFACE)

if(MSVC)
    target_compile_options(eurosim_warnings INTERFACE /W4 /permissive- /utf-8)
    if(EUROSIM_WARNINGS_AS_ERRORS)
        target_compile_options(eurosim_warnings INTERFACE /WX)
    endif()
else()
    target_compile_options(eurosim_warnings INTERFACE -Wall -Wextra -Wpedantic)
    if(EUROSIM_WARNINGS_AS_ERRORS)
        target_compile_options(eurosim_warnings INTERFACE -Werror)
    endif()
endif()
