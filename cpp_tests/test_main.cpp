// test_main.cpp - Catch2 v3 main entry point
// This file provides the main() function for Catch2

#include <catch2/catch_session.hpp>

int main(int argc, char* argv[]) {
    Catch::Session session;
    
    // Custom configuration if needed
    session.configData().showDurations = Catch::ShowDurations::Always;
    
    return session.run(argc, argv);
}
