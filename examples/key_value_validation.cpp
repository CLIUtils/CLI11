// Copyright (c) 2017-2026, University of Cincinnati, developed by Henry Schreiner
// under NSF AWARD 1414736 and by the respective contributors.
// All rights reserved.
//
// SPDX-License-Identifier: BSD-3-Clause

#include <CLI/CLI.hpp>

#include <iostream>
#include <map>
#include <string>
#include <vector>

int main(int argc, char **argv) {
    CLI::App app{"Validate alternating keys and values"};
    std::vector<std::string> entries;
    const std::map<std::string, std::vector<std::string>> allowed{{"key1", {"value1", "value2"}},
                                                                  {"key2", {"foo", "bar", "baz"}}};
    app.add_option("entries", entries, "Alternating keys and values")->required();
    app.callback([&]() {
        if(entries.size() % 2 != 0)
            throw CLI::ValidationError("entries", "Each key needs a value");
        for(std::size_t i = 0; i < entries.size(); i += 2) {
            auto key = allowed.find(entries[i]);
            if(key == allowed.end())
                throw CLI::ValidationError("entries", "Unknown key: " + entries[i]);
            bool valid = false;
            for(const auto &value : key->second)
                if(value == entries[i + 1])
                    valid = true;
            if(!valid)
                throw CLI::ValidationError(entries[i], "Invalid value: " + entries[i + 1]);
        }
    });
    CLI11_PARSE(app, argc, argv);
    for(std::size_t i = 0; i < entries.size(); i += 2)
        std::cout << entries[i] << '=' << entries[i + 1] << '\n';
}
