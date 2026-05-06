#include <iostream>
#include <fstream>
#include <filesystem>
#include <string>
#include <vector>
#include <regex>

namespace fs = std::filesystem;


struct ProjectConfig {
    std::string name;
    std::string type;
    std::string author;

    int year;
    bool use_conan = true;
    bool use_github_actions = true;
    std::vector<std::string> conan_requires;
    
    bool validate() const {
        if (name.empty() || !std::regex_search(name, std::regex("^[a-z_][a-z0-9_]*$"))) {
            std::cerr << "Error: Project name must be lowercase snake_case\n";
            return false;
        }
        if (type != "exe" && type != "lib") {
            std::cerr << "Error: Type must be 'exe' or 'lib'\n";
            return false;
        }
        return true;
    }
};

class SkeletonGenerator {
    public:
        explicit SkeletonGenerator(ProjectConfig cfg) : config_(std::move(cfg)) {}

        bool generate() const {
            if (!config_.validate()) return false;
            if (!create_root_directory()) return false;

            create_directory_structure();
            generate_cmake_files();
            generate_source_files();
            generate_test_harness();
            generate_auxiliary_files();

            if (config_.use_github_actions) generate_ci_workflow();
            
            std::cout << "project '" << config_.name << "' generated successfully.\n";
            std::cout << "Next: cd " << config_.name << " && mkdir build && cd build && cmake ..\n";

            return true;
        }

        private:
            bool create_root_directory() const {
                if (fs::exists(config_.name)) {
                    std::cerr << "Error: Directory '" << config_.name << "' already exist.\n";
                    return false;
                }

                fs::create_directory(config_.name);
                return true;
            }

            void create_directory_structure() const {
                const std::vector<std::string> dirs = {
                    "include/" + config_.name,
                    "src",
                    "tests",
                    "cmake",
                    "docs",
                    "external",
                    ".github/workflows"
                };

                for (const auto& d : dirs) {
                    fs::create_directories(config_.name + "/" + d);
                }
            }

            void generate_cmake_files() const {
                write_root_cmakelists();
                write_src_cmakelists();
                write_tests_cmakelists();
                write_conan_cmake_module();

                if (config_.use_conan) write_conanfile();
            }

            void write_root_cmakelists() const {
                std::ofstream cmakelists(config_.name + "/CMakeLists.txt");

             cmakelists << R"(cmake_minimum_required(VERSION 3.22) project(${PROJECT_NAME} LENGUAGE CXX)
                        set(CMAKE_CXX_STANDARD 20)
                        set(CMAKE_CXX_STANDARD_REQUIRED ON)
                        set(CMAKE_CXX_EXTENSIONS OFF)
                        set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

                        if (CMAKE_BUILD_TYPE MATCHES Debug) 
                            add_compile_options(-fsanitize=address,undefined)
                            add_link_options(-fsanitize=address,undifined)
                            endif()

                            include(${CMAKE_SOURCE_DIR}/cmake/conan.cmake)
                            run_conan()
                            add_subdirectory(src)
                            enable_testing()
                            add_subdirectory(tests)  
             )";
             
             if (config_.type == "exe") {
                cmakelists << "\nadd_executable(${PROJECT_NAME}src/main.cpp)\n";
                cmakelists << "target_include_directories(${PROJECT_NAME})\n";
             } else {
                cmakelists << "target_include_directories(${PROJECT_NAME} PUBLIC include)\n";
             }
             
             if (config_.use_conan) {
                cmakelists << "target_link_libraries(${PROJECT_NAME} PRIVATE CONAN_PKGS)\n";
             }

             cmakelists << "\n# Clang-Tidy integration\n";
             cmakelists << "find_program(CLANG_TIDY_EXE) NAMES clang-tidy\n";
             cmakelists << "if (CLANG_TIDY_EXE)\n;";
             cmakelists << "set(CMAKE_CXX_CLANG_TIDY \"${CLANG_TIDY_EXE};-checks=*, -cert-*, -google-*, -modernize-*\")\n";
             cmakelists << "endif()\n";
            }

            void write_src_cmakelists() const {
                std::ofstream src_cmake(config_.name + "/src/CMakeLists.txt");

                if (config_.type == "exe") {
                    src_cmake << R"(add_executab;e(${PROJECT_NAME} main.cpp)
                    target_link_libraries(${PROJECT_NAME} PRIVATE CONNAN_PKGS)
                    )";
                } else {
                    src_cmake << "add_library(${PROJECT_NAME} " << config_.name << ".cpp)\n";
                    src_cmake << "target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_SOURCE_DIR}/include)\n";
                    src_cmake << "target_include_directories(${PROJECT_NAME} PUBLIC ${CMAKE_SOURCE_DIR}/include)\n";
                }
            }

            void write_tests_cmakelists() const {
                std::ofstream test_cmake(config_.name + "/tests/CMakeLists.txt");
                test_cmake << R"(
                find_package(Catch2 REQUIRED)
                add_executable(units_tests
                    main.cpp
                    test_core.cpp
                )

                target_link_libraries(unit_tests PRIVATE ${PROJECT_NAME} Catch2::Catch2)

                include(CTest)
                include(Catch)
                catch_discover_tests(unit_tests)
                )";
            }
           
            void write_conan_cmake_module() const {
                std::ofstream conan_cmake(config_.name + "/cmake/conan.cmake");
                conan_cmake << R"(marco(run_conan)
                    if (NOT EXISTS "${CMAKE_BINARY_DIR}/conan.cmake")
                        message(STATUS "Downloading conan.cmake from https://github.com/conan-io/cmake-conan")

                        file(DOWNLOAD "https://raw.githubusercontent.com/conan-io/cmake-conan/v018.1/conan.cmake")\
                        "${CMAKE_BINARY_DIR}/conan.cmake"
                        TLS_VERIFY ON)
                    endif()

                    include(${CMAKE_BINARY_DIR}/conan.cmake)

                    conan_cmake_configure(REQUIRES)
                    )";

                for (const auto& req : config_.conan_requires) {
                    
                    conan_cmake << "             " << req << "\n";
                }

                if (config_.conan_requires.empty()) {
                    conan_cmake << "catch2/3.5.0\n";
                }

                conan_cmake << R"(GENERATORS cmake_find_package_multi
                    IMPORT "bin, *.dll -> ./bin"
                           "lib, *dylib* -> ./bin" 
                    )
                    conan_cmake_autodetect(settings)
                    conan_cmake_install(PATH_OR_REFERENCE . BUILD missing
                    REMOTE conancenter 
                    SETTINGS ${settings})

                    endmacro()
            )";    
            }

            void write_conanfile() const {
                std::ofstream conanfile(config_.name + "/conanfile.txt");
                conanfile << R"([requires])";

                for (const auto& req : config_.conan_requires) {
                    conanfile << req << "\n";
                }

                if (config_.conan_requires.empty()) {
                    conanfile << "catch2/3.5.0/n";
                }
                conanfile << R"(
                [generators]
                cmake_find_package_multi

                [imports]
                bin, *dll -> ./bin
                lib, *.dylib -> ./bin
                )";
            }
            
            void generate_source_files() const {
                if (config_.type == "exe") {
                    generate_main_cpp();
                }

                generate_core_header();
                generate_core_source();
            }

            void generate_main_cpp() const {
                std::ofstream main(config_.name + "/src/main.cpp");
                main << R"(
                // main.cpp - Entry point
                #include <"config_.name << "/"<< config_.name << R"(.hpp>
                #include <iostream>

                int main(int argc, char* argv[]) {
                    )" << camel_case(config_.name) << R"(
                    app(")" << config_.name << R"(");
                    app.run();
                return 0;
                }    
            )";
            }

            void generate_core_header() const {
                std::ofstream header(config_.name + "/include/" + config_.name + "/" + config_.name + ".hpp");
                header << R"(// )" << config_.name << R"(.hpp
                    #programa once

                    #include <string>
                    #include <iostream>

                    namespace )" << config_.name << R"( {
                    class )" << camel_case(config_.name) << R"(
                    {
                    public:
                        explicit )" << camel_case(config_.name) << R"((std::string name);
                    ~)"<< camel_case(config_.name) << R"( ()
                    noexcept = default;

                        void run();

                        private:
                        std::string name_;
            };

            } // namespace )" <<config_.name << R"(
            )";
           }

           void generate_core_source() const {
                std::ofstream source(config_.name + "/src/" + config_.name + ".cpp");
                source << R"(// )" << config_.name << R"(.cpp
                #include <)" << config_.name << R"(/)" << config_.name << R"(.hpp>
                namespace )" << config_.name << R"({)" << camel_case(config_.name) << R"(::)" << 
                camel_case(config_.name) << R"((std::string name)
                    : name_ (std::move(name)) {
                        std::cout << "Initializing " << name_ << "\\n";
                    }

                void )" << camel_case(config_.name) <<
                R"(::run() {
                    std::out << "Running core logic in " << name_ << "\\n";
                        //TODO: Add real functionality
                }
                
            } // namespace )" << config_.name << R"()";
           }

            void generate_test_harness() const {
                generate_test_main();
                generate_example_test();
            }

            void generate_test_main() const {
                std::ofstream test_main(config_.name + "/test/main.cpp");
                test_main << R"(
                // tests/main.cpp
                #define CATCH_CONFIG_MAIN
                #include <catch2/catch.hpp>
                )";
            }

            void generate_example_test() const {
                std::ofstream example_test(config_.name + "/test/test_core.cpp");
                example_test << R"(
                //test/test_core(config_.name)
                #include <catch2/catch.hpp>
                #include <)" << config_.name << R"(/)" << config_.name << R"(.hpp> 
                using namespace )" << config_.name << R"(
                TEST_CASE(")" << camel_case(config_.name) << R"(construction", "[core]") {)"
                << camel_case(config_.name) << R"(app("test"); 
                REQUIRE_NOTHROW(app.run());
                TEST_CASE(")" << camel_case(config_.name) << R"( name preservation", "[core]") {
                    const std::string name = "preserved"; )"
                    << camel_case(config_.name) << R"(app(name); //Internal state not exposed - design principle 
                    REQUIRE(true); // Placeholder 
                    }
                )";
            }

            void generate_auxiliary_files() const {
                write_readme();
                write_license();
                write_clang_format();
                write_gitignore();
                write_cppcheck_config();
            }

            void write_readme() const {
                std::ofstream readme(config_.name + "/README.md");
                readme << "# " << config_.name << "\n\n";
                readme << "Generated by **Skeleton Builder** © " << config_.year << " " << config_.author << "\n\n";
                readme << "## Test\n\n";
                readme << "```\n\n";
                readme << "```bach/n";
                readme << "ctest --output-on-failure\n";
                readme << "```\n";
            }

            void write_license() const {
                std::ofstream license(config_.name + "/LICENSE");
                license << R"(MIT License Copyright (c) )" 
                << config_.year << " " << config_.author << R"(
                
                    Permission is hereby granted, free of charge, to any person obtaining a copy
                    of this software and associated documentation files (the “Software”), to deal
                    in the Software without restriction, including without limitation the rights
                    to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
                    copies of the Software, and to permit persons to whom the Software is
                    furnished to do so, subject to the following conditions:

                    The above copyright notice and this permission notice shall be included in all
                    copies or substantial portions of the Software.

                    THE SOFTWARE IS PROVIDED “AS IS”, WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
                    IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
                    FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
                    AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
                    LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
                    OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
                    SOFTWARE.
                    
                )";
            }

        void write_clang_format() const {
            std::ofstream format(config_.name + "/.clang_format");
            format << R"(BaseOnStyle: Google 
            IndentWidth: 4
            ColumnLimit: 100
            AllowShortFunctionsOnASingleLine: Inline
            DerivePointerAlignment: false
            PointerAlignment: Left
            )";
        } 

        void write_gitignore() const {
            std::ofstream gi(config_.name + "/.gitignore");
            gi << R"(# Build 
            build/
            *.ninja
            CMakeCache.txt
            CmakeFiles/
            # IDE
            .vscode/
            .idea/
            *swp

            #Conan
            conan.lock
            conanfile.txt.bak

            #Binaries
            bin/
            lib/
            )";
        }

        void write_cppcheck_config() const {
            std::ofstream cppcheck(config_.name + "/.cppcheck.xml");
            cppcheck << R"(<?xml version="1.0"?)
            <cppcheck>
                <check-level>exhaustive</check-level>
                <inconclusive>true</inconclusive>
                <standards>c++20</standards>
            </cppchecks>
            )";
        }

        void generate_ci_workflow() const {
            std::ofstream workflow(config_.name + "/.github/workflows/ci.yml");
            workflow << R"(name: CI
            on:
                push:
                    branches: [master]
                pull_request:
                    branches: [master]
                jobs:
                    build:
                        runs-on:ubuntu-latest
                        container: conan/gcc:12

                        steps
                            -uses: actions/checkout@v3
                            
                            -name: Install Conan
                            run: pip install conan

                            -name: Configure
                            run: |
                                mkdir build
                                cd build
                                cmake .. -DCMAKE_BUILD_TYPE=
                                -name: Build
                                run: cmake --build build

                                -name: Test
                                run: ctest --test-dir build --output-on-failure
            )";
        }

        //Utility: snake_case -> CamelCase
        static std::string camel_case(const std::string& s) {
            std::string result;
            bool capitalize = true;
            for (char c : s) {
                if (c == '_') {
                    capitalize = true;
                } else if (capitalize) {
                    result += std::toupper(c);
                    capitalize = false;
                } else {
                    result += std::tolower(c);
                }
            }
            return result;
        }

        const ProjectConfig config_;
    };
    

    int main(int argc, char *argv[]) {
        if (argc < 4) {
            std::cerr << R"(Usage: skeleton_builder <name> <exe|lib> <author> [options]

            Options:
            noconan         Disable  Conan
            nogithub        Disable Gihub Actions
                req:<packages>  Add Conan requirements
                (e.g., req:protobuf/3.21.12)
                
                Example:
                    skeleton_builder monitoring_service exe "Platform Team" req:protobuf/3.21.12
        )";
            return 1;
        }
        
        ProjectConfig cfg;
        cfg.name = argv[1];
        cfg.type = argv[2];
        cfg.author = argv[3];
        cfg.year = 2026;

        for (int i = 4; i < argc; ++i) {
            std::string arg = argv[i];
            if (arg == "noconan") {
                cfg.use_conan = false;
            } else if (arg == "nogithub") {
                cfg.use_github_actions = false;
            } else if (arg.rfind("req:")) {
                cfg.conan_requires.push_back(arg.substr(4));
            }
        }

        SkeletonGenerator gen(cfg);
        return gen.generate() ? 0 : 1;
    } 