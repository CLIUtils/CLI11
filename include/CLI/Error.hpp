// Copyright (c) 2017-2026, University of Cincinnati, developed by Henry Schreiner
// under NSF AWARD 1414736 and by the respective contributors.
// All rights reserved.
//
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

// IWYU pragma: private, include "CLI/CLI.hpp"

// [CLI11:public_includes:set]
#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>
// [CLI11:public_includes:end]

// CLI library includes
#include "Macros.hpp"
#include "StringTools.hpp"

namespace CLI {
// [CLI11:error_hpp:verbatim]

// Use one of these on all error classes.
// These are temporary and are undef'd at the end of this file.
#define CLI11_ERROR_DEF(parent, name)                                                                                  \
  protected:                                                                                                           \
    name(std::string ename, std::string msg, int exit_code) : parent(std::move(ename), std::move(msg), exit_code) {}   \
    name(std::string ename, std::string msg, ExitCodes exit_code)                                                      \
        : parent(std::move(ename), std::move(msg), exit_code) {}                                                       \
                                                                                                                       \
  public:                                                                                                              \
    name(std::string msg, ExitCodes exit_code) : parent(#name, std::move(msg), exit_code) {}                           \
    name(std::string msg, int exit_code) : parent(#name, std::move(msg), exit_code) {}

// This is added after the one above if a class is used directly and builds its own message
#define CLI11_ERROR_SIMPLE(name)                                                                                       \
    explicit name(std::string msg) : name(#name, std::move(msg), ExitCodes::name) {}

/// These codes are part of every error in CLI. They can be obtained from e using e.exit_code or as a quick shortcut,
/// int values from e.get_error_code().
enum class ExitCodes : int {
    Success = 0,
    IncorrectConstruction = 100,
    BadNameString,
    OptionAlreadyAdded,
    FileError,
    ConversionError,
    ValidationError,
    RequiredError,
    RequiresError,
    ExcludesError,
    ExtrasError,
    ConfigError,
    InvalidError,
    HorribleError,
    OptionNotFound,
    ArgumentMismatch,
    BaseClass = 127
};

// Error definitions

/// @defgroup error_group Errors
/// @brief Errors thrown by CLI11
///
/// These are the errors that can be thrown. Some of them, like CLI::Success, are not really errors.
/// @{

/// All errors derive from this one
class Error : public std::runtime_error {
    int actual_exit_code;
    std::string error_name{"Error"};

  public:
    CLI11_NODISCARD int get_exit_code() const { return actual_exit_code; }

    CLI11_NODISCARD std::string get_name() const { return error_name; }

    Error(std::string name, std::string msg, int exit_code = static_cast<int>(ExitCodes::BaseClass))
        : runtime_error(msg), actual_exit_code(exit_code), error_name(std::move(name)) {}

    Error(std::string name, std::string msg, ExitCodes exit_code)
        : Error(std::move(name), std::move(msg), static_cast<int>(exit_code)) {}
};

// Note: Using Error::Error constructors does not work on GCC 4.7

/// Construction errors (not in parsing)
class ConstructionError : public Error {
    CLI11_ERROR_DEF(Error, ConstructionError)
};

/// Thrown when an option is set to conflicting values (non-vector and multi args, for example)
class IncorrectConstruction : public ConstructionError {
    CLI11_ERROR_DEF(ConstructionError, IncorrectConstruction)
    CLI11_ERROR_SIMPLE(IncorrectConstruction)
    static IncorrectConstruction PositionalFlag(std::string name) {
        return IncorrectConstruction(name + ": Flags cannot be positional");
    }
    static IncorrectConstruction Set0Opt(std::string name) {
        return IncorrectConstruction(name + ": Cannot set 0 expected, use a flag instead");
    }
    static IncorrectConstruction SetFlag(std::string name) {
        return IncorrectConstruction(name + ": Cannot set an expected number for flags");
    }
    static IncorrectConstruction ChangeNotVector(std::string name) {
        return IncorrectConstruction(name + ": You can only change the expected arguments for vectors");
    }
    static IncorrectConstruction AfterMultiOpt(std::string name) {
        return IncorrectConstruction(
            name + ": You can't change expected arguments after you've changed the multi option policy!");
    }
    static IncorrectConstruction MissingOption(std::string name) {
        return IncorrectConstruction("Option " + name + " is not defined");
    }
    static IncorrectConstruction MultiOptionPolicy(std::string name) {
        return IncorrectConstruction(name + ": multi_option_policy only works for flags and exact value options");
    }
};

/// Thrown on construction of a bad name
class BadNameString : public ConstructionError {
    CLI11_ERROR_DEF(ConstructionError, BadNameString)
    CLI11_ERROR_SIMPLE(BadNameString)
    static BadNameString OneCharName(std::string name) { return BadNameString("Invalid one char name: " + name); }
    static BadNameString MissingDash(std::string name) {
        return BadNameString("Long names strings require 2 dashes " + name);
    }
    static BadNameString BadLongName(std::string name) { return BadNameString("Bad long name: " + name); }
    static BadNameString BadPositionalName(std::string name) {
        return BadNameString("Invalid positional Name: " + name);
    }
    static BadNameString ReservedName(std::string name) {
        return BadNameString("Names '-','--','++' are reserved and not allowed as option names " + name);
    }
    static BadNameString MultiPositionalNames(std::string name) {
        return BadNameString("Only one positional name allowed, remove: " + name);
    }
};

/// Thrown when an option already exists
class OptionAlreadyAdded : public ConstructionError {
    CLI11_ERROR_DEF(ConstructionError, OptionAlreadyAdded)
    explicit OptionAlreadyAdded(std::string name)
        : OptionAlreadyAdded(name + " is already added", ExitCodes::OptionAlreadyAdded) {}
    static OptionAlreadyAdded Requires(std::string name, std::string other) {
        return {name + " requires " + other, ExitCodes::OptionAlreadyAdded};
    }
    static OptionAlreadyAdded Excludes(std::string name, std::string other) {
        return {name + " excludes " + other, ExitCodes::OptionAlreadyAdded};
    }
};

// Parsing errors

/// Anything that can error in Parse
class ParseError : public Error {
    CLI11_ERROR_DEF(Error, ParseError)
};

// Not really "errors"

/// This is a successful completion on parsing, supposed to exit
class Success : public ParseError {
    CLI11_ERROR_DEF(ParseError, Success)
    Success() : Success("Successfully completed, should be caught and quit", ExitCodes::Success) {}
};

/// -h or --help on command line
class CallForHelp : public Success {
    CLI11_ERROR_DEF(Success, CallForHelp)
    CallForHelp() : CallForHelp("This should be caught in your main function, see examples", ExitCodes::Success) {}
};

/// Usually something like --help-all on command line
class CallForAllHelp : public Success {
    CLI11_ERROR_DEF(Success, CallForAllHelp)
    CallForAllHelp()
        : CallForAllHelp("This should be caught in your main function, see examples", ExitCodes::Success) {}
};

/// -v or --version on command line
class CallForVersion : public Success {
    CLI11_ERROR_DEF(Success, CallForVersion)
    CallForVersion()
        : CallForVersion("This should be caught in your main function, see examples", ExitCodes::Success) {}
};

/// Does not output a diagnostic in CLI11_PARSE, but allows main() to return with a specific error code.
class RuntimeError : public ParseError {
    CLI11_ERROR_DEF(ParseError, RuntimeError)
    explicit RuntimeError(int exit_code = 1) : RuntimeError("Runtime error", exit_code) {}
};

/// Thrown when parsing an INI file and it is missing
class FileError : public ParseError {
    CLI11_ERROR_DEF(ParseError, FileError)
    CLI11_ERROR_SIMPLE(FileError)
    static FileError Missing(std::string name) { return FileError(name + " was not readable (missing?)"); }
};

/// Thrown when conversion call back fails, such as when an int fails to coerce to a string
class ConversionError : public ParseError {
    CLI11_ERROR_DEF(ParseError, ConversionError)
    CLI11_ERROR_SIMPLE(ConversionError)

  public:
    /// Identifies which conversion-error path produced this exception.
    /// Unknown is used for constructors that only receive a finished message.
    enum class Reason { Unknown, ValueNotAllowed, FailedConversion, TooManyInputsFlag, TrueFalse };

    /// Information available when the conversion error was created.
    /// An empty invalid_value or input_values collection can itself be valid input,
    /// so availability flags distinguish these from information not provided.
    struct Details {
        Reason reason{Reason::Unknown};
        std::string option_name{};
        std::string invalid_value{};
        bool has_invalid_value{false};
        std::vector<std::string> input_values{};
        bool has_input_values{false};
    };

  private:
    Details details_{};

  public:
    /// Read conversion context without parsing the message returned by what().
    CLI11_NODISCARD const Details &get_details() const { return details_; }

    ConversionError(std::string member, std::string name)
        : ConversionError("The value " + member + " is not an allowed value for " + name) {
        details_.reason = Reason::ValueNotAllowed;
        details_.option_name = std::move(name);
        details_.invalid_value = std::move(member);
        details_.has_invalid_value = true;
    }
    ConversionError(std::string name, std::vector<std::string> results)
        : ConversionError("Could not convert: " + name + " = " + detail::join(results)) {
        details_.reason = Reason::FailedConversion;
        details_.option_name = std::move(name);
        details_.input_values = std::move(results);
        details_.has_input_values = true;
    }
    static ConversionError TooManyInputsFlag(std::string name) {
        ConversionError error(name + ": too many inputs for a flag");
        error.details_.reason = Reason::TooManyInputsFlag;
        error.details_.option_name = std::move(name);
        return error;
    }
    static ConversionError TrueFalse(std::string name) {
        ConversionError error(name + ": Should be true/false or a number");
        error.details_.reason = Reason::TrueFalse;
        error.details_.option_name = std::move(name);
        return error;
    }
};

/// Thrown when validation of results fails
class ValidationError : public ParseError {
    CLI11_ERROR_DEF(ParseError, ValidationError)
    CLI11_ERROR_SIMPLE(ValidationError)
    explicit ValidationError(std::string name, std::string msg) : ValidationError(name + ": " + msg) {}
};

/// Thrown when a requirement for options or subcommands is not met
class RequiredError : public ParseError {
    CLI11_ERROR_DEF(ParseError, RequiredError)

  public:
    enum class Reason {
        Unknown,
        MissingNamedItem,
        MissingOption,
        MissingSubcommand,
        MissingOptionGroup,
        SubcommandCount,
        OptionCount
    };

    /// Context available when the required error was created.
    /// A supplied maximum of zero means unlimited.
    struct Details {
        Reason reason{Reason::Unknown};
        std::string item_name{};
        std::size_t min_count{0};
        bool has_min_count{false};
        std::size_t max_count{0};
        bool has_max_count{false};
        std::size_t used_count{0};
        bool has_used_count{false};
        std::string option_list{};
    };

  private:
    Details details_{};

    static std::string option_message(std::size_t min_option,
                                      std::size_t max_option,
                                      std::size_t used,
                                      const std::string &option_list) {
        if((min_option == 1) && (max_option == 1) && (used == 0))
            return "Exactly 1 option from [" + option_list + "] is required";

        if((min_option == 1) && (max_option == 1) && (used > 1))
            return "Exactly 1 option from [" + option_list +
                   "] is required but " + std::to_string(used) +
                   " were given";

        if((min_option == 1) && (used == 0))
            return "At least 1 option from [" + option_list +
                   "] is required";

        if(used < min_option)
            return "Requires at least " + std::to_string(min_option) +
                   " options used but only " + std::to_string(used) +
                   " were given from [" + option_list + "]";

        if(max_option == 1)
            return "Requires at most 1 options be given from [" +
                   option_list + "]";

        return "Requires at most " + std::to_string(max_option) +
               " options be used but " + std::to_string(used) +
               " were given from [" + option_list + "]";
    }

  public:
    /// Read requirement context without parsing what().
    CLI11_NODISCARD const Details &get_details() const {
        return details_;
    }

    explicit RequiredError(std::string name)
        : RequiredError(name + " is required", ExitCodes::RequiredError) {
        details_.reason = Reason::MissingNamedItem;
        details_.item_name = std::move(name);
    }

    static RequiredError MissingOption(std::string name) {
        RequiredError error(std::move(name));
        error.details_.reason = Reason::MissingOption;
        return error;
    }

    static RequiredError MissingSubcommand(std::string name) {
        RequiredError error(std::move(name));
        error.details_.reason = Reason::MissingSubcommand;
        return error;
    }

    static RequiredError MissingOptionGroup(std::string name) {
        RequiredError error(std::move(name));
        error.details_.reason = Reason::MissingOptionGroup;
        return error;
    }

    static RequiredError Subcommand(std::size_t min_subcom) {
        RequiredError error(
            min_subcom == 1
                ? "A subcommand is required"
                : "Requires at least " + std::to_string(min_subcom) +
                      " subcommands",
            ExitCodes::RequiredError);

        error.details_.reason = Reason::SubcommandCount;
        error.details_.min_count = min_subcom;
        error.details_.has_min_count = true;
        return error;
    }

    static RequiredError Subcommand(std::size_t min_subcom,
                                    std::size_t used) {
        RequiredError error = Subcommand(min_subcom);
        error.details_.used_count = used;
        error.details_.has_used_count = true;
        return error;
    }

    static RequiredError Option(std::size_t min_option,
                                std::size_t max_option,
                                std::size_t used,
                                const std::string &option_list) {
        RequiredError error(
            option_message(min_option, max_option, used, option_list),
            ExitCodes::RequiredError);

        error.details_.reason = Reason::OptionCount;
        error.details_.min_count = min_option;
        error.details_.has_min_count = true;
        error.details_.max_count = max_option;
        error.details_.has_max_count = true;
        error.details_.used_count = used;
        error.details_.has_used_count = true;
        error.details_.option_list = option_list;
        return error;
    }
};

/// Thrown when the wrong number of arguments has been received
class ArgumentMismatch : public ParseError {
    CLI11_ERROR_DEF(ParseError, ArgumentMismatch)
    CLI11_ERROR_SIMPLE(ArgumentMismatch)

  public:
    /// The kind of argument mismatch. Unknown means the error was made from a message alone.
    enum class Reason { Unknown, Exact, AtLeast, AtMost, TypedAtLeast, FlagOverride, PartialType };

    /// Original context for constructing an ArgumentMismatch message.
    /// count means the expected count, minimum/maximum count, or per-element count,
    /// depending on the reason, a missing count is distinguished from the value zero.
    struct Details {
        Reason reason{Reason::Unknown};
        std::string option_name{};
        int count{0};
        bool has_count{false};
        std::size_t received{0};
        bool has_received{false};
        std::string type_name{};
    };

  private:
    Details details_{};

  public:
    /// Get the original mismatch context without parsing what().
    /// For message-only errors, reason is Unknown and count fields are unavailable.
    CLI11_NODISCARD const Details &get_details() const { return details_; }

    ArgumentMismatch(std::string name, int expected, std::size_t received)
        : ArgumentMismatch(expected > 0 ? ("Expected exactly " + std::to_string(expected) + " arguments to " + name +
                                           ", got " + std::to_string(received))
                                        : ("Expected at least " + std::to_string(-expected) + " arguments to " + name +
                                           ", got " + std::to_string(received)),
                           ExitCodes::ArgumentMismatch) {
        details_.reason = expected > 0 ? Reason::Exact : Reason::AtLeast;
        details_.option_name = std::move(name);
        details_.count = expected > 0 ? expected : -expected;
        details_.has_count = true;
        details_.received = received;
        details_.has_received = true;
    }

    static ArgumentMismatch AtLeast(std::string name, int num, std::size_t received) {
        ArgumentMismatch error(name + ": At least " + std::to_string(num) + " required but received " +
                               std::to_string(received));
        error.details_.reason = Reason::AtLeast;
        error.details_.option_name = std::move(name);
        error.details_.count = num;
        error.details_.has_count = true;
        error.details_.received = received;
        error.details_.has_received = true;
        return error;
    }
    static ArgumentMismatch AtMost(std::string name, int num, std::size_t received) {
        ArgumentMismatch error(name + ": At most " + std::to_string(num) + " required but received " +
                               std::to_string(received));
        error.details_.reason = Reason::AtMost;
        error.details_.option_name = std::move(name);
        error.details_.count = num;
        error.details_.has_count = true;
        error.details_.received = received;
        error.details_.has_received = true;
        return error;
    }
    static ArgumentMismatch TypedAtLeast(std::string name, int num, std::string type) {
        ArgumentMismatch error(name + ": " + std::to_string(num) + " required " + type + " missing");
        error.details_.reason = Reason::TypedAtLeast;
        error.details_.option_name = std::move(name);
        error.details_.count = num;
        error.details_.has_count = true;
        error.details_.type_name = std::move(type);
        return error;
    }
    static ArgumentMismatch FlagOverride(std::string name) {
        ArgumentMismatch error(name + " was given a disallowed flag override");
        error.details_.reason = Reason::FlagOverride;
        error.details_.option_name = std::move(name);
        return error;
    }
    static ArgumentMismatch PartialType(std::string name, int num, std::string type) {
        ArgumentMismatch error(name + ": " + type + " only partially specified: " + std::to_string(num) +
                               " required for each element");
        error.details_.reason = Reason::PartialType;
        error.details_.option_name = std::move(name);
        error.details_.count = num;
        error.details_.has_count = true;
        error.details_.type_name = std::move(type);
        return error;
    }
};

/// Thrown when a requires option is missing
class RequiresError : public ParseError {
    CLI11_ERROR_DEF(ParseError, RequiresError)
    RequiresError(std::string curname, std::string subname)
        : RequiresError(curname + " requires " + subname, ExitCodes::RequiresError) {}
};

/// Thrown when an excludes option is present
class ExcludesError : public ParseError {
    CLI11_ERROR_DEF(ParseError, ExcludesError)
    ExcludesError(std::string curname, std::string subname)
        : ExcludesError(curname + " excludes " + subname, ExitCodes::ExcludesError) {}
};

/// Thrown when too many positionals or options are found
class ExtrasError : public ParseError {
    CLI11_ERROR_DEF(ParseError, ExtrasError)

  public:
    /// Information available when the extras error was created.
    struct Details {
        std::string app_name{};
        bool has_app_name{false};
        std::vector<std::string> unexpected_args{};
        bool has_unexpected_args{false};
    };

  private:
    Details details_{};

  public:
    /// Read the unexpected arguments without parsing what().
    CLI11_NODISCARD const Details &get_details() const {
        return details_;
    }

    explicit ExtrasError(std::vector<std::string> args)
        : ExtrasError((args.size() > 1
                           ? "The following arguments were not expected: "
                           : "The following argument was not expected: ") +
                          detail::join(args, " "),
                      ExitCodes::ExtrasError) {
        details_.unexpected_args = std::move(args);
        details_.has_unexpected_args = true;
    }

    ExtrasError(const std::string &name, std::vector<std::string> args)
        : ExtrasError((name.empty() ? std::string{} : name + ": ") +
                          (args.size() > 1
                               ? "The following arguments were not expected: "
                               : "The following argument was not expected: ") +
                          detail::join(args, " "),
                      ExitCodes::ExtrasError) {
        details_.app_name = name;
        details_.has_app_name = true;
        details_.unexpected_args = std::move(args);
        details_.has_unexpected_args = true;
    }
};

/// Thrown when extra values are found in an INI file
class ConfigError : public ParseError {
    CLI11_ERROR_DEF(ParseError, ConfigError)
    CLI11_ERROR_SIMPLE(ConfigError)
    static ConfigError Extras(std::string item) { return ConfigError("INI was not able to parse " + item); }
    static ConfigError NotConfigurable(std::string item) {
        return ConfigError(item + ": This option is not allowed in a configuration file");
    }
};

/// Thrown when validation fails before parsing
class InvalidError : public ParseError {
    CLI11_ERROR_DEF(ParseError, InvalidError)
    explicit InvalidError(std::string name)
        : InvalidError(name + ": Too many positional arguments with unlimited expected args", ExitCodes::InvalidError) {
    }
};

/// This is just a safety check to verify selection and parsing match - you should not ever see it
/// Strings are directly added to this error, but again, it should never be seen.
class HorribleError : public ParseError {
    CLI11_ERROR_DEF(ParseError, HorribleError)
    CLI11_ERROR_SIMPLE(HorribleError)
};

// After parsing

/// Thrown when counting a nonexistent option
class OptionNotFound : public Error {
    CLI11_ERROR_DEF(Error, OptionNotFound)
    explicit OptionNotFound(std::string name) : OptionNotFound(name + " not found", ExitCodes::OptionNotFound) {}
};

#undef CLI11_ERROR_DEF
#undef CLI11_ERROR_SIMPLE

/// @}

// [CLI11:error_hpp:end]
}  // namespace CLI
