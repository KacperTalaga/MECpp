# eurosim_add_test_suite(<module> <sources...> LINKS <targets...>)
# Creates target eurosim_<module>_tests and registers its Catch2 test cases with CTest.
function(eurosim_add_test_suite module)
    cmake_parse_arguments(PARSE_ARGV 1 ARG "" "" "LINKS")
    set(target eurosim_${module}_tests)
    add_executable(${target} ${ARG_UNPARSED_ARGUMENTS})
    target_link_libraries(${target} PRIVATE ${ARG_LINKS} Catch2::Catch2WithMain eurosim_warnings)
    target_compile_definitions(${target} PRIVATE
        EUROSIM_DATA_DIR="${PROJECT_SOURCE_DIR}/data"
        EUROSIM_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data")
    catch_discover_tests(${target})
endfunction()

# support goes first: other suites link eurosim_test_support.
foreach(module IN ITEMS support core io model tournament montecarlo report app)
    if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/${module}/CMakeLists.txt")
        add_subdirectory(${module})
    endif()
endforeach()
