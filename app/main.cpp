#include <CLI/CLI.hpp>

#include <iostream>

#include "app.hpp"
#include "cli.hpp"

int main(int argc, char** argv) {
    CLI::App cli{"EuroSim - UEFA EURO simulator"};
    eurosim::app::CliOptions options;
    eurosim::app::configureCli(cli, options);
    CLI11_PARSE(cli, argc, argv);
    return eurosim::app::runApp(options, std::cout, std::cerr);
}
