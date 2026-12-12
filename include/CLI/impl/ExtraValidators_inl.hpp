// Copyright (c) 2017-2026, University of Cincinnati, developed by Henry Schreiner
// under NSF AWARD 1414736 and by the respective contributors.
// All rights reserved.
//
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

// IWYU pragma: private, include "CLI/CLI.hpp"
#include "../ExtraValidators.hpp"

#if (defined(CLI11_ENABLE_EXTRA_VALIDATORS) && CLI11_ENABLE_EXTRA_VALIDATORS != 0) ||                                  \
    (!defined(CLI11_DISABLE_EXTRA_VALIDATORS) || CLI11_DISABLE_EXTRA_VALIDATORS == 0)

#include "../Encoding.hpp"
#include "../Macros.hpp"
#include "../StringTools.hpp"
#include "../TypeTools.hpp"

// [CLI11:public_includes:set]
#include <algorithm>
#include <cstdint>
#include <functional>
#include <initializer_list>
#include <map>
#include <string>
#include <system_error>
#include <vector>
// [CLI11:public_includes:end]

namespace CLI {
// [CLI11:extra_validators_inl_hpp:verbatim]

namespace detail {

CLI11_INLINE IPV4Validator::IPV4Validator() : Validator("IPV4") {
    func_ = [](std::string &ip_addr) {
        auto cdot = std::count(ip_addr.begin(), ip_addr.end(), '.');
        if(cdot != 3u) {
            return std::string("Invalid IPV4 address: must have 3 separators");
        }
        auto result = CLI::detail::split(ip_addr, '.');
        int num = 0;
        for(const auto &var : result) {
            // lexical_cast also accepts "true" (as 1) and strips group
            // separators (',' and '_'), so check the octet is numeric first.
            // The supported forms are kept: optional '+' and surrounding
            // whitespace, decimal, and 0x/0b/0o prefixed values.
            auto octet = trim_copy(var);
            if(!octet.empty() && octet.front() == '+') {
                octet.erase(octet.begin());
            }
            std::size_t digits_begin = 0;
            char max_digit = '9';
            bool hex = false;
            if(octet.size() > 2 && octet[0] == '0') {
                if(octet[1] == 'x' || octet[1] == 'X') {
                    digits_begin = 2;
                    hex = true;
                } else if(octet[1] == 'b' || octet[1] == 'B') {
                    digits_begin = 2;
                    max_digit = '1';
                } else if(octet[1] == 'o' || octet[1] == 'O') {
                    digits_begin = 2;
                    max_digit = '7';
                }
            }
            bool numeric = digits_begin < octet.size();
            for(std::size_t i = digits_begin; numeric && i < octet.size(); ++i) {
                const char c = octet[i];
                numeric = (c >= '0' && c <= max_digit) || (hex && ((c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')));
            }
            if(!numeric) {
                return std::string("Failed parsing number (") + var + ')';
            }
            using CLI::detail::lexical_cast;
            bool retval = lexical_cast(var, num);
            if(!retval) {
                return std::string("Failed parsing number (") + var + ')';
            }
            if(num < 0 || num > 255 || var.find('-') != std::string::npos) {
                return std::string("Each IP number must be between 0 and 255 ") + var;
            }
        }
        return std::string{};
    };
}

}  // namespace detail

CLI11_INLINE AsSizeValue::AsSizeValue(bool kb_is_1000) : AsNumberWithUnit(get_mapping(kb_is_1000)) {
    if(kb_is_1000) {
        description("SIZE [b, kb(=1000b), kib(=1024b), ...]");
    } else {
        description("SIZE [b, kb(=1024b), ...]");
    }
}

CLI11_INLINE std::map<std::string, AsSizeValue::result_t> AsSizeValue::init_mapping(bool kb_is_1000) {
    std::map<std::string, result_t> m;
    result_t k_factor = kb_is_1000 ? 1000 : 1024;
    result_t ki_factor = 1024;
    result_t k = 1;
    result_t ki = 1;
    m["b"] = 1;
    for(std::string p : {"k", "m", "g", "t", "p", "e"}) {
        k *= k_factor;
        ki *= ki_factor;
        m[p] = k;
        m[p + "b"] = k;
        m[p + "i"] = ki;
        m[p + "ib"] = ki;
    }
    return m;
}

CLI11_INLINE const std::map<std::string, AsSizeValue::result_t> &AsSizeValue::get_mapping(bool kb_is_1000) {
    if(kb_is_1000) {
        static auto m = init_mapping(true);
        return m;
    }
    static auto m = init_mapping(false);
    return m;
}

#if defined(CLI11_ENABLE_EXTRA_VALIDATORS) && CLI11_ENABLE_EXTRA_VALIDATORS != 0
// new extra validators

#if defined CLI11_HAS_FILESYSTEM && CLI11_HAS_FILESYSTEM > 0
namespace detail {
CLI11_INLINE PermissionValidator::PermissionValidator(Permission permission) {
    std::filesystem::perms permission_code = std::filesystem::perms::none;
    std::string permission_name;
    switch(permission) {
    case Permission::read:
        permission_code = std::filesystem::perms::owner_read | std::filesystem::perms::group_read |
                          std::filesystem::perms::others_read;
        permission_name = "read";
        break;
    case Permission::write:
        permission_code = std::filesystem::perms::owner_write | std::filesystem::perms::group_write |
                          std::filesystem::perms::others_write;
        permission_name = "write";
        break;
    case Permission::exec:
        permission_code = std::filesystem::perms::owner_exec | std::filesystem::perms::group_exec |
                          std::filesystem::perms::others_exec;
        permission_name = "exec";
        break;
    case Permission::none:
    default:
        permission_code = std::filesystem::perms::none;
        break;
    }
    func_ = [permission_code](std::string &path) {
        std::error_code ec;
        auto p = std::filesystem::path(path);
        if(!std::filesystem::exists(p, ec)) {
            return std::string("Path does not exist: ") + path;
        }
        if(ec) {
            return std::string("Error checking path: ") + ec.message();  // LCOV_EXCL_LINE
        }
        if(permission_code == std::filesystem::perms::none) {
            return std::string{};
        }
        auto perms = std::filesystem::status(p, ec).permissions();
        if(ec) {
            return std::string("Error checking path status: ") + ec.message();  // LCOV_EXCL_LINE
        }
        if((perms & permission_code) == std::filesystem::perms::none) {
            return std::string("Path does not have required permissions: ") + path;
        }
        return std::string{};
    };
    description("Path with " + permission_name + " permission");
}
}  // namespace detail

CLI11_INLINE FileSizeValidator::FileSizeValidator(std::uint64_t min_size, std::uint64_t max_size) {
    std::string desc;
    if(max_size == 0) {
        desc = "File size at least " + std::to_string(min_size) + " bytes";
    } else {
        desc = "File size between " + std::to_string(min_size) + " and " + std::to_string(max_size) + " bytes";
    }
    description(desc);
    func_ = [min_size, max_size](std::string &path) {
        std::error_code ec;
        auto p = std::filesystem::path(path);
        if(!std::filesystem::exists(p, ec)) {
            return std::string("File does not exist: ") + path;
        }
        if(ec) {
            return std::string("Error checking file: ") + ec.message();  // LCOV_EXCL_LINE
        }
        auto size = std::filesystem::file_size(p, ec);
        if(ec) {
            return std::string("Error getting file size: ") + ec.message();  // LCOV_EXCL_LINE
        }
        if(size < min_size) {
            return std::string("File size ") + std::to_string(size) + " bytes is less than minimum " +
                   std::to_string(min_size) + " bytes";
        }
        if(max_size > 0 && size > max_size) {
            return std::string("File size ") + std::to_string(size) + " bytes exceeds maximum " +
                   std::to_string(max_size) + " bytes";
        }
        return std::string{};
    };
}
#endif

#endif
// [CLI11:extra_validators_inl_hpp:end]
}  // namespace CLI

#endif
