// Copyright (c) 2017-2026, University of Cincinnati, developed by Henry Schreiner
// under NSF AWARD 1414736 and by the respective contributors.
// All rights reserved.
//
// SPDX-License-Identifier: BSD-3-Clause

#pragma once

// IWYU pragma: private, include "CLI/CLI.hpp"

// This include is only needed for IDEs to discover symbols
#include "../Formatter.hpp"

// [CLI11:public_includes:set]
#include <algorithm>
#include <cstddef>
#include <functional>
#include <map>
#include <ostream>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
// [CLI11:public_includes:end]

namespace CLI {
// [CLI11:formatter_inl_hpp:verbatim]
namespace detail {
CLI11_INLINE std::string colorize_help(std::string text, const char *color, bool enabled) {
    if(enabled && !text.empty())
        return color + text + "\033[0m";
    return text;
}

// Measure help columns in bytes as usual, excluding ANSI SGR (style) sequences.
CLI11_INLINE std::size_t help_text_width(const std::string &text, bool colored) {
    auto width = text.size();
    if(colored) {
        auto start = text.find("\033[");
        while(start != std::string::npos) {
            const auto end = text.find_first_not_of("0123456789;", start + 2);
            if(end == std::string::npos)
                break;
            if(text[end] == 'm') {
                width -= end - start + 1;
                start = text.find("\033[", end + 1);
            } else {
                start = text.find("\033[", end);
            }
        }
    }
    return width;
}

CLI11_INLINE std::size_t
write_help_column(std::ostream &out, const std::string &text, int column_width, std::size_t text_width) {
    const auto width = static_cast<std::size_t>((std::max)(column_width, 0));
    out << text;
    if(text_width < width)
        out << std::string(width - text_width, ' ');
    return (std::max)(width, text_width);
}

CLI11_INLINE std::string indent_block(const std::string &input, const std::string &indent) {
    std::stringstream out;
    bool line_start = true;

    for(char ch : input) {
        if(line_start && ch != '\n') {
            out << indent;
        }
        out << ch;
        line_start = (ch == '\n');
    }

    return out.str();
}
}  // namespace detail

CLI11_INLINE void FormatterBase::long_option_alignment_ratio(float ratio) {
    long_option_alignment_ratio_ =
        (ratio >= 0.0f) ? ((ratio <= 1.0f) ? ratio : 1.0f / ratio) : ((ratio < -1.0f) ? 1.0f / (-ratio) : -ratio);
}

CLI11_NODISCARD CLI11_INLINE std::string FormatterBase::get_label(std::string key) const {
    auto it = labels_.find(key);
    return it != labels_.end() ? it->second : default_label(key);
}

CLI11_INLINE FormatterLambda::FormatterLambda(funct_t funct) : lambda_(std::move(funct)) {}

CLI11_INLINE std::string FormatterLambda::make_help(const App *app, std::string name, AppFormatMode mode) const {
    return lambda_(app, name, mode);
}

CLI11_INLINE std::string
Formatter::make_group(std::string group, bool is_positional, std::vector<const Option *> opts) const {
    std::stringstream out;

    out << '\n' << detail::colorize_help(std::move(group), "\033[1;33m", color_enabled_) << ":\n";
    for(const Option *opt : opts) {
        out << make_option(opt, is_positional);
    }

    return out.str();
}

CLI11_INLINE std::string Formatter::make_positionals(const App *app) const {
    std::vector<const Option *> opts =
        app->get_options([](const Option *opt) { return !opt->get_group().empty() && opt->get_positional(); });

    if(opts.empty())
        return {};

    return make_group(get_label("POSITIONALS"), true, opts);
}

CLI11_INLINE std::string Formatter::make_groups(const App *app, AppFormatMode mode) const {
    std::stringstream out;
    std::vector<std::string> groups = app->get_groups();

    // Options
    for(const std::string &group : groups) {
        std::vector<const Option *> opts = app->get_options([app, mode, &group](const Option *opt) {
            return opt->get_group() == group                     // Must be in the right group
                   && opt->nonpositional()                       // Must not be a positional
                   && (mode != AppFormatMode::Sub                // If mode is Sub, then
                       || (app->get_help_ptr() != opt            // Ignore help pointer
                           && app->get_help_all_ptr() != opt));  // Ignore help all pointer
        });
        if(!group.empty() && !opts.empty()) {
            out << make_group(group, false, opts);

            // Removed double newline between groups for consistency of help text
            // if(group != groups.back())
            //    out << "\n";
        }
    }

    return out.str();
}

CLI11_INLINE std::string Formatter::make_description(const App *app) const {
    std::string desc = app->get_description();
    auto min_options = app->get_require_option_min();
    auto max_options = app->get_require_option_max();

    if(app->get_required()) {
        desc += " " + get_label("REQUIRED") + " ";
    }

    if(min_options > 0) {
        if(max_options == min_options) {
            desc += " \n[Exactly " + std::to_string(min_options) + " of the following options are required]";
        } else if(max_options > 0) {
            desc += " \n[Between " + std::to_string(min_options) + " and " + std::to_string(max_options) +
                    " of the following options are required]";
        } else {
            desc += " \n[At least " + std::to_string(min_options) + " of the following options are required]";
        }
    } else if(max_options > 0) {
        desc += " \n[At most " + std::to_string(max_options) + " of the following options are allowed]";
    }

    return (!desc.empty()) ? desc + "\n\n" : std::string{};
}

CLI11_INLINE std::string Formatter::make_usage(const App *app, std::string name) const {
    std::string usage = app->get_usage();
    if(!usage.empty()) {
        return usage + "\n\n";
    }

    std::stringstream out;
    out << '\n';

    if(name.empty())
        out << detail::colorize_help(get_label("Usage"), "\033[1;33m", color_enabled_) << ':';
    else
        out << detail::colorize_help(std::move(name), "\033[1;33m", color_enabled_);

    std::vector<std::string> groups = app->get_groups();

    // Print an Options badge if any options exist
    std::vector<const Option *> non_pos_options =
        app->get_options([](const Option *opt) { return opt->nonpositional(); });
    if(!non_pos_options.empty())
        out << " [" << get_label("OPTIONS") << "]";

    // Positionals need to be listed here
    std::vector<const Option *> positionals =
        app->get_options([](const Option *opt) { return !opt->get_group().empty() && opt->get_positional(); });

    // Print out positionals if any are left
    if(!positionals.empty()) {
        // Convert to help names
        std::vector<std::string> positional_names;
        positional_names.reserve(positionals.size());
        for(const auto *opt : positionals) {
            positional_names.push_back(make_option_usage(opt));
        }

        out << " " << detail::join(positional_names, " ");
    }

    // Add a marker if subcommands are expected or optional
    if(!app->get_subcommands(
               [](const CLI::App *subc) { return ((!subc->get_disabled()) && (!subc->get_name().empty())); })
            .empty()) {
        out << ' ' << (app->get_require_subcommand_min() == 0 ? "[" : "")
            << get_label(app->get_require_subcommand_max() == 1 ? "SUBCOMMAND" : "SUBCOMMANDS")
            << (app->get_require_subcommand_min() == 0 ? "]" : "");
    }

    out << "\n\n";

    return out.str();
}

CLI11_INLINE std::string Formatter::make_footer(const App *app) const {
    std::string footer = app->get_footer();
    if(footer.empty()) {
        return std::string{};
    }
    return '\n' + footer + '\n';
}

CLI11_INLINE std::string Formatter::make_help(const App *app, std::string name, AppFormatMode mode) const {
    // This immediately forwards to the make_expanded method. This is done this way so that subcommands can
    // have overridden formatters
    if(mode == AppFormatMode::Sub)
        return make_expanded(app, mode);

    std::stringstream out;
    if((app->get_name().empty()) && (app->get_parent() != nullptr)) {
        if(app->get_group() != "SUBCOMMANDS") {
            out << detail::colorize_help(app->get_group(), "\033[1;33m", color_enabled_) << ':';
        }
    }
    if(is_description_paragraph_formatting_enabled()) {
        detail::streamOutAsParagraph(
            out, make_description(app), description_paragraph_width_, "");  // Format description as paragraph
    } else {
        out << make_description(app);
    }
    out << make_usage(app, name);
    out << make_positionals(app);
    out << make_groups(app, mode);
    out << make_subcommands(app, mode);
    std::string footer_string = make_footer(app);

    if(is_footer_paragraph_formatting_enabled()) {
        detail::streamOutAsParagraph(out, footer_string, footer_paragraph_width_);  // Format footer as paragraph
    } else {
        out << footer_string;
    }

    return out.str();
}

CLI11_INLINE std::string Formatter::make_subcommands(const App *app, AppFormatMode mode) const {
    std::stringstream out;

    std::vector<const App *> subcommands = app->get_subcommands({});

    // Make a list in definition order of the groups seen
    std::vector<std::string> subcmd_groups_seen;
    for(const App *com : subcommands) {
        if(com->get_name().empty()) {
            if(!com->get_group().empty() && com->get_group().front() != '+') {
                auto expanded = make_expanded(com, mode);
                // add expansion in one place so each group has subgroups beneath it
                out << expanded;
            }
            continue;
        }
        std::string group_key = com->get_group();
        std::string group_key_lower = detail::to_lower(group_key);
        if(!group_key.empty() &&
           std::find_if(subcmd_groups_seen.begin(), subcmd_groups_seen.end(), [&group_key_lower](const std::string &a) {
               return detail::to_lower(a) == group_key_lower;
           }) == subcmd_groups_seen.end())
            subcmd_groups_seen.push_back(group_key);
    }

    // For each group, filter out and print subcommands
    for(const std::string &group : subcmd_groups_seen) {
        out << '\n' << detail::colorize_help(group, "\033[1;33m", color_enabled_) << ":\n";
        std::vector<const App *> subcommands_group = app->get_subcommands(
            [&group](const App *sub_app) { return detail::to_lower(sub_app->get_group()) == detail::to_lower(group); });
        for(const App *new_com : subcommands_group) {
            if(new_com->get_name().empty())
                continue;
            if(mode != AppFormatMode::All) {
                out << make_subcommand(new_com);
            } else {
                out << new_com->help(new_com->get_name(), AppFormatMode::Sub);
                out << '\n';
            }
        }
    }

    return out.str();
}

CLI11_INLINE std::string Formatter::make_subcommand(const App *sub) const {
    std::stringstream out;
    std::string name = "  " + detail::colorize_help(sub->get_display_name(true), "\033[1;36m", color_enabled_);
    if(sub->get_required())
        name += " " + detail::colorize_help(get_label("REQUIRED"), "\033[1;31m", color_enabled_);

    const auto name_width = detail::help_text_width(name, color_enabled_);
    detail::write_help_column(out, name, static_cast<int>(column_width_), name_width);

    const std::string desc = sub->get_description();
    if(!desc.empty()) {
        bool skipFirstLinePrefix = true;
        if(name_width >= column_width_) {
            out << '\n';
            skipFirstLinePrefix = false;
        }
        detail::streamOutAsParagraph(
            out, desc, right_column_width_, std::string(column_width_, ' '), skipFirstLinePrefix);
    }
    out << '\n';
    return out.str();
}

CLI11_INLINE std::string Formatter::make_expanded(const App *sub, AppFormatMode mode) const {
    std::stringstream out;
    const bool is_option_group = sub->get_name().empty();
    const std::string body_indent = is_option_group ? "  " : "";

    out << detail::colorize_help(sub->get_display_name(true), "\033[1;36m", color_enabled_) << '\n';

    if(is_description_paragraph_formatting_enabled()) {
        detail::streamOutAsParagraph(
            out, make_description(sub), description_paragraph_width_, body_indent);  // Format description as paragraph
    } else {
        out << detail::indent_block(make_description(sub), body_indent) << '\n';
    }

    if(sub->get_name().empty() && !sub->get_aliases().empty()) {
        detail::format_aliases(out, sub->get_aliases(), column_width_ + 2);
    }

    out << detail::indent_block(make_positionals(sub), body_indent);
    out << detail::indent_block(make_groups(sub, mode), body_indent);
    out << detail::indent_block(make_subcommands(sub, mode), body_indent);
    std::string footer_string = make_footer(sub);

    if(mode == AppFormatMode::Sub && !footer_string.empty()) {
        const auto *parent = sub->get_parent();
        std::string parent_footer = (parent != nullptr) ? make_footer(sub->get_parent()) : std::string{};
        if(footer_string == parent_footer) {
            footer_string = "";
        }
    }
    if(!footer_string.empty()) {
        if(is_footer_paragraph_formatting_enabled()) {
            detail::streamOutAsParagraph(out, footer_string, footer_paragraph_width_);  // Format footer as paragraph
        } else {
            out << footer_string;
        }
    }
    return out.str();
}

CLI11_INLINE std::string Formatter::make_option(const Option *opt, bool is_positional) const {
    std::stringstream out;
    if(is_positional) {
        const std::string left = "  " +
                                 detail::colorize_help(make_option_name(opt, true), "\033[1;36m", color_enabled_) +
                                 make_option_opts(opt);
        const std::string desc = make_option_desc(opt);
        const auto left_width = detail::help_text_width(left, color_enabled_);
        detail::write_help_column(out, left, static_cast<int>(column_width_), left_width);

        if(!desc.empty()) {
            bool skipFirstLinePrefix = true;
            if(left_width >= column_width_) {
                out << '\n';
                skipFirstLinePrefix = false;
            }
            detail::streamOutAsParagraph(
                out, desc, right_column_width_, std::string(column_width_, ' '), skipFirstLinePrefix);
        }
    } else {
        const std::string namesCombined = make_option_name(opt, false);
        const std::string opts = make_option_opts(opt);
        const std::string desc = make_option_desc(opt);

        // Split all names at comma and sort them into short names and long names
        const auto names = detail::split(namesCombined, ',');
        std::vector<std::string> vshortNames;
        std::vector<std::string> vlongNames;
        std::for_each(names.begin(), names.end(), [&vshortNames, &vlongNames](const std::string &name) {
            if(name.find("--", 0) != std::string::npos)
                vlongNames.push_back(name);
            else
                vshortNames.push_back(name);
        });

        // Assemble short and long names
        std::string shortNames = detail::join(vshortNames, ", ");
        std::string longNames = detail::join(vlongNames, ", ");

        // Short names take enough width to align long names at the desired ratio
        const auto shortNamesColumnWidth =
            static_cast<int>(static_cast<float>(column_width_) * long_option_alignment_ratio_);
        const auto longNamesColumnWidth = static_cast<int>(column_width_) - shortNamesColumnWidth;
        int shortNamesOverSize = 0;

        // Print short names
        std::size_t short_text_width = 0;
        if(!shortNames.empty()) {
            shortNames = "  " + detail::colorize_help(std::move(shortNames), "\033[1;32m", color_enabled_);
            if(longNames.empty() && !opts.empty())
                shortNames += opts;  // Add opts if only short names and no long names
            if(!longNames.empty())
                shortNames += ",";
            short_text_width = detail::help_text_width(shortNames, color_enabled_);
            if(static_cast<int>(short_text_width) >= shortNamesColumnWidth) {
                shortNames += " ";
                ++short_text_width;
                shortNamesOverSize = static_cast<int>(short_text_width) - shortNamesColumnWidth;
            }
        }
        const auto short_column_width =
            detail::write_help_column(out, shortNames, shortNamesColumnWidth, short_text_width);

        // Adjust long name column width in case of short names column reaching into long names column
        shortNamesOverSize =
            (std::min)(shortNamesOverSize, longNamesColumnWidth);  // Prevent negative result with unsigned integers
        const auto adjustedLongNamesColumnWidth = longNamesColumnWidth - shortNamesOverSize;

        // Print long names
        std::size_t long_text_width = 0;
        if(!longNames.empty()) {
            longNames = detail::colorize_help(std::move(longNames), "\033[1;36m", color_enabled_);
            if(!opts.empty())
                longNames += opts;
            long_text_width = detail::help_text_width(longNames, color_enabled_);
            if(static_cast<int>(long_text_width) >= adjustedLongNamesColumnWidth) {
                longNames += " ";
                ++long_text_width;
            }
        }
        const auto long_column_width =
            detail::write_help_column(out, longNames, adjustedLongNamesColumnWidth, long_text_width);

        if(!desc.empty()) {
            bool skipFirstLinePrefix = true;
            if(short_column_width + long_column_width > column_width_) {
                out << '\n';
                skipFirstLinePrefix = false;
            }
            detail::streamOutAsParagraph(
                out, desc, right_column_width_, std::string(column_width_, ' '), skipFirstLinePrefix);
        }
    }

    out << '\n';
    return out.str();
}

CLI11_INLINE std::string Formatter::make_option_name(const Option *opt, bool is_positional) const {
    if(is_positional)
        return opt->get_name(true, false);

    return opt->get_name(false, true, !enable_default_flag_values_);
}

CLI11_INLINE std::string Formatter::make_option_opts(const Option *opt) const {
    std::stringstream out;
    // Help output should be stable across runs, so sort pointer-based sets by option name before printing.
    const auto print_option_set = [&out](const std::set<Option *> &options) {
        std::vector<const Option *> sorted(options.begin(), options.end());
        std::sort(sorted.begin(), sorted.end(), [](const Option *lhs, const Option *rhs) {
            return lhs->get_name() < rhs->get_name();
        });
        for(const Option *op : sorted)
            out << " " << op->get_name();
    };

    if(!opt->get_option_text().empty()) {
        out << " " << opt->get_option_text();
    } else {
        if(opt->get_type_size() != 0) {
            if(enable_option_type_names_) {
                if(!opt->get_type_name().empty()) {
                    out << " " << get_label(opt->get_type_name());
                    // Show the delimiter on the type, a trailing "..." only means space separated values
                    if(opt->get_delimiter() != '\0')
                        out << opt->get_delimiter() << "...";
                }
            }
            if(enable_option_defaults_) {
                if(!opt->get_default_str().empty())
                    out << " [" << detail::colorize_help(opt->get_default_str(), "\033[2m", color_enabled_) << "] ";
            }
            if(opt->get_expected_max() == detail::expected_max_vector_size)
                out << " ...";
            else if(opt->get_expected_min() > 1)
                out << " x " << opt->get_expected();

            if(opt->get_required())
                out << ' ' << detail::colorize_help(get_label("REQUIRED"), "\033[1;31m", color_enabled_);
        }
        if(!opt->get_envname().empty())
            out << " (" << get_label("Env") << ":" << opt->get_envname() << ")";
        if(!opt->get_needs().empty()) {
            out << " " << get_label("Needs") << ":";
            print_option_set(opt->get_needs());
        }
        if(!opt->get_excludes().empty()) {
            out << " " << get_label("Excludes") << ":";
            print_option_set(opt->get_excludes());
        }
    }
    return out.str();
}

CLI11_INLINE std::string Formatter::make_option_desc(const Option *opt) const { return opt->get_description(); }

CLI11_INLINE std::string Formatter::make_option_usage(const Option *opt) const {
    // Note that these are positionals usages
    std::stringstream out;
    out << make_option_name(opt, true);
    if(opt->get_expected_max() >= detail::expected_max_vector_size)
        out << "...";
    else if(opt->get_expected_max() > 1)
        out << "(" << opt->get_expected() << "x)";

    return opt->get_required() ? out.str() : "[" + out.str() + "]";
}
// [CLI11:formatter_inl_hpp:end]
}  // namespace CLI
