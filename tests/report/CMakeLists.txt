eurosim_add_test_suite(report
    console_report_test.cpp
    csv_report_test.cpp
    json_report_test.cpp
    LINKS eurosim_report eurosim_test_support nlohmann_json::nlohmann_json)
