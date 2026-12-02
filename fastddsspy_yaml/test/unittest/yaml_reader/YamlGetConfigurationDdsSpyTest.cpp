// Copyright 2024 Proyectos y Sistemas de Mantenimiento SL (eProsima).
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//     http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <cpp_utils/testing/gtest_aux.hpp>
#include <gtest/gtest.h>

#include <set>
#include <string>
#include <vector>

#include <fastddsspy_yaml/CommandlineArgsSpy.hpp>
#include <fastddsspy_yaml/YamlReaderConfiguration.hpp>

using namespace eprosima;

/**
 * Check DdsSpyConfiguration structure creation.
 *
 * CASES:
 *  Check if chooses correctly log configuration when parsing from terminal and from YAML.
 *  In this case, it checks that:
 *    - The error filter is the one configured through the YAML
 *    - The warning filter is the one configured through the Command-Line
 *    - The info filter is the default (FASTDDSSPY)
 */
TEST(YamlGetConfigurationDdsSpyTest, get_ddsspy_configuration_yaml_vs_commandline)
{
    spy::yaml::CommandlineArgsSpy commandline_args;

    // Setting CommandLine arguments as if configured from CommandLine
    commandline_args.log_filter[utils::VerbosityKind::Warning].set_value("FASTDDSSPY|DDSPIPE|DEBUG");

    const char* yml_str =
            R"(
            specs:
              logging:
                verbosity: info
                filter:
                  error: "DEBUG"
                  warning: "FASTDDSSPY"
        )";

    Yaml yml = YAML::Load(yml_str);

    // Load configuration from YAML
    spy::yaml::Configuration configuration(yml, &commandline_args);

    utils::Formatter error_msg;

    ASSERT_TRUE(configuration.ddspipe_configuration.log_configuration.is_valid(error_msg));
    ASSERT_EQ(configuration.ddspipe_configuration.log_configuration.verbosity.get_value(), utils::VerbosityKind::Info);
    ASSERT_EQ(
        configuration.ddspipe_configuration.log_configuration.filter[utils::VerbosityKind::Error].get_value(),
        "DEBUG");
    ASSERT_EQ(
        configuration.ddspipe_configuration.log_configuration.filter[utils::VerbosityKind::Warning].get_value(),
        "FASTDDSSPY|DDSPIPE|DEBUG");
    ASSERT_EQ(
        configuration.ddspipe_configuration.log_configuration.filter[utils::VerbosityKind::Info].get_value(),
        "FASTDDSSPY");
}

/**
 * Check that a domain ID set through the Command-Line overrides the one set through the YAML.
 */
TEST(YamlGetConfigurationDdsSpyTest, get_ddsspy_configuration_domain_override_from_commandline)
{
    spy::yaml::CommandlineArgsSpy commandline_args;
    commandline_args.domain.set_value(12);

    const char* yml_str =
            R"(
            dds:
              domain: 5
        )";

    Yaml yml = YAML::Load(yml_str);

    // Load configuration from YAML
    spy::yaml::Configuration configuration(yml, &commandline_args);

    // Command-line domain must win over the yaml-specified one
    ASSERT_EQ(configuration.dds_configuration->domain.domain_id, 12);
}

/**
 * Check that a Configuration can be built from a "dds:" section alone,
 * with no "specs:" section at all.
 */
TEST(YamlGetConfigurationDdsSpyTest, get_ddsspy_configuration_dds_only_no_specs)
{
    const char* yml_str =
            R"(
            dds:
                domain: 3
        )";

    Yaml yml = YAML::Load(yml_str);

    spy::yaml::Configuration configuration(yml);

    ASSERT_EQ(configuration.dds_configuration->domain.domain_id, 3);
    ASSERT_EQ(configuration.n_threads, 12u); // untouched default, since specs was never read
}

/**
 * Check the IDL types configuration.
 *
 * CASES:
 *  Check that the IDL types paths, include paths and priority are read from the YAML.
 */
TEST(YamlGetConfigurationDdsSpyTest, get_ddsspy_configuration_idl_types)
{
    const char* yml_str =
            R"(
            dds:
              idl-types-paths:
                - "types/Second.idl"
                - "types/First.idl"
              idl-include-paths:
                - "include/z"
                - "include/a"
              idl-types-priority: false
        )";

    Yaml yml = YAML::Load(yml_str);

    spy::yaml::Configuration configuration(yml);

    // The include paths keep their order, as it is the search order
    const std::set<std::string> idl_types_paths{"types/First.idl", "types/Second.idl"};
    const std::vector<std::string> idl_include_paths{"include/z", "include/a"};

    ASSERT_EQ(configuration.dds_configuration->idl_types_paths, idl_types_paths);
    ASSERT_EQ(configuration.dds_configuration->idl_include_paths, idl_include_paths);
    ASSERT_FALSE(configuration.dds_configuration->idl_types_priority);
}

/**
 * Check the default IDL types configuration.
 *
 * CASES:
 *  Check that without IDL types tags no IDL types are loaded and the IDL types have priority.
 */
TEST(YamlGetConfigurationDdsSpyTest, get_ddsspy_configuration_idl_types_defaults)
{
    const char* yml_str =
            R"(
            dds:
              domain: 0
        )";

    Yaml yml = YAML::Load(yml_str);

    spy::yaml::Configuration configuration(yml);

    ASSERT_TRUE(configuration.dds_configuration->idl_types_paths.empty());
    ASSERT_TRUE(configuration.dds_configuration->idl_include_paths.empty());
    ASSERT_TRUE(configuration.dds_configuration->idl_types_priority);
}

int main(
        int argc,
        char** argv)
{
    ::testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
