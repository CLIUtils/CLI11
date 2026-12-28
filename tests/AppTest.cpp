// Copyright (c) 2017-2026, University of Cincinnati, developed by Henry Schreiner
// under NSF AWARD 1414736 and by the respective contributors.
// All rights reserved.
//
// SPDX-License-Identifier: BSD-3-Clause

// A user override makes the RTTI detection test below meaningless.
#ifdef CLI11_USE_STATIC_RTTI
#define CLI11_TEST_RTTI_OVERRIDDEN
#endif

#include "app_helper.hpp"

#include <array>
#include <cmath>
#include <complex>
#include <cstdint>
#include <limits>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#ifdef _WIN32
#define PLATFORM_TEXT(x) _PLATFORM_TEXT(x)
#define _PLATFORM_TEXT(x) L##x
using tchar = wchar_t;
#include <process.h>
#else
#define PLATFORM_TEXT(x) x
using tchar = char;
#include <csignal>
#include <cstring>
#include <spawn.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

TEST_CASE_METHOD(TApp, "OneFlagShort", "[app]") {
    app.add_flag("-c,--count");
    args = {"-c"};
    run();
    CHECK(app.count("-c") == 1u);
    CHECK(app.count("--count") == 1u);
}

TEST_CASE_METHOD(TApp, "OneFlagShortValues", "[app]") {
    app.add_flag("-c{v1},--count{v2}");
    args = {"-c"};
    run();
    CHECK(app.count("-c") == 1u);
    CHECK(app.count("--count") == 1u);
    const auto &v = app["-c"]->results();
    CHECK("v1" == v[0]);

    CHECK_THROWS_AS(app["--invalid"], CLI::OptionNotFound);
}

TEST_CASE_METHOD(TApp, "OneFlagShortValuesAs", "[app]") {
    auto *flg = app.add_flag("-c{1},--count{2}");
    args = {"-c"};
    run();
    const auto *opt = app["-c"];
    CHECK(1 == opt->as<int>());
    args = {"--count"};
    run();
    CHECK(2 == opt->as<int>());
    flg->take_first();
    args = {"-c", "--count"};
    run();
    CHECK(1 == opt->as<int>());
    flg->take_last();
    CHECK(2 == opt->as<int>());
    flg->multi_option_policy(CLI::MultiOptionPolicy::Throw);
    CHECK_THROWS_AS(opt->as<int>(), CLI::ArgumentMismatch);
    flg->multi_option_policy(CLI::MultiOptionPolicy::TakeAll);
    auto vec = opt->as<std::vector<int>>();
    CHECK(1 == vec[0]);
    CHECK(2 == vec[1]);

    flg->multi_option_policy(CLI::MultiOptionPolicy::Sum);
    vec = opt->as<std::vector<int>>();
    CHECK(3 == vec[0]);
    CHECK(vec.size() == 1);

    flg->multi_option_policy(CLI::MultiOptionPolicy::Join);
    CHECK("1\n2" == opt->as<std::string>());
    flg->delimiter(',');
    CHECK("1,2" == opt->as<std::string>());
    flg->multi_option_policy(CLI::MultiOptionPolicy::Reverse)->expected(1, 300);
    vec = opt->as<std::vector<int>>();
    REQUIRE(vec.size() == 2U);
    CHECK(2 == vec[0]);
    CHECK(1 == vec[1]);
}

// argc==0 (achievable via execve with an empty argv) must not underflow or dereference argv[0]
TEST_CASE_METHOD(TApp, "ParseZeroArgc", "[app]") {
    app.name("preset_name");
    app.add_flag("-c,--count");
    const char *const *argv = nullptr;
    CHECK_NOTHROW(app.parse(0, argv));
    // the preset name must be left untouched
    CHECK(app.get_name() == "preset_name");
    CHECK(app.count("--count") == 0u);
}

TEST_CASE_METHOD(TApp, "OneFlagShortWindows", "[app]") {
    app.add_flag("-c,--count");
    args = {"/c"};
    app.allow_windows_style_options();
    run();
    CHECK(app.count("-c") == 1u);
    CHECK(app.count("--count") == 1u);
}

TEST_CASE_METHOD(TApp, "CountNonExist", "[app]") {
    app.add_flag("-c,--count");
    args = {"-c"};
    run();
    CHECK_THROWS_AS(app.count("--nonexist"), CLI::OptionNotFound);
}

TEST_CASE_METHOD(TApp, "OneFlagLong", "[app]") {
    app.add_flag("-c,--count");
    args = {"--count"};
    run();
    CHECK(app.count("-c") == 1u);
    CHECK(app.count("--count") == 1u);
}

TEST_CASE_METHOD(TApp, "DashedOptions", "[app]") {
    app.add_flag("-c");
    app.add_flag("--q");
    app.add_flag("--this,--that");

    args = {"-c", "--q", "--this", "--that"};
    run();
    CHECK(app.count("-c") == 1u);
    CHECK(app.count("--q") == 1u);
    CHECK(app.count("--this") == 2u);
    CHECK(app.count("--that") == 2u);
}

TEST_CASE_METHOD(TApp, "DashedOptionsSingleString", "[app]") {
    app.add_flag("-c");
    app.add_flag("--q");
    app.add_flag("--this,--that");

    app.parse("-c --q --this --that");
    CHECK(app.count("-c") == 1u);
    CHECK(app.count("--q") == 1u);
    CHECK(app.count("--this") == 2u);
    CHECK(app.count("--that") == 2u);
}

TEST_CASE_METHOD(TApp, "StrangeFlagNames", "[app]") {
    app.add_flag("-=");
    app.add_flag("--t\tt");
    app.add_flag("-{");
    CHECK_THROWS_AS(app.add_flag("--t t"), CLI::ConstructionError);
    args = {"-=", "--t\tt"};
    run();
    CHECK(app.count("-=") == 1u);
    CHECK(app.count("--t\tt") == 1u);
}

TEST_CASE_METHOD(TApp, "RequireOptionsError", "[app]") {
    app.add_flag("-c");
    app.add_flag("--q");
    app.add_flag("--this,--that");
    app.set_help_flag("-h,--help");
    app.set_help_all_flag("--help_all");
    app.require_option(1, 2);
    try {
        app.parse("-c --q --this --that");
    } catch(const CLI::RequiredError &re) {
        CHECK_THAT(re.what(), !Contains("-h,--help"));
        CHECK_THAT(re.what(), !Contains("help_all"));
    }

    CHECK_NOTHROW(app.parse("-c --q"));
    CHECK_NOTHROW(app.parse("-c --this --that"));
}

TEST_CASE_METHOD(TApp, "BoolFlagOverride", "[app]") {
    bool val{false};
    auto *flg = app.add_flag("--this,--that", val);

    app.parse("--this");
    CHECK(val);
    app.parse("--this=false");
    CHECK(!val);
    flg->disable_flag_override(true);
    app.parse("--this");
    CHECK(val);
    // this is allowed since the matching string is the default
    app.parse("--this=true");
    CHECK(val);

    CHECK_THROWS_AS(app.parse("--this=false"), CLI::ArgumentMismatch);
    // try a string that specifies 'use default val'
    CHECK_NOTHROW(app.parse("--this={}"));
}

TEST_CASE_METHOD(TApp, "OneFlagRef", "[app]") {
    int ref{0};
    app.add_flag("-c,--count", ref);
    args = {"--count"};
    run();
    CHECK(app.count("-c") == 1u);
    CHECK(app.count("--count") == 1u);
    CHECK(ref == 1);
}

TEST_CASE_METHOD(TApp, "OneFlagRefValue", "[app]") {
    int ref{0};
    app.add_flag("-c,--count", ref);
    args = {"--count=7"};
    run();
    CHECK(app.count("-c") == 1u);
    CHECK(app.count("--count") == 1u);
    CHECK(ref == 7);
}

TEST_CASE_METHOD(TApp, "OneFlagRefValueFalse", "[app]") {
    int ref{0};
    auto *flg = app.add_flag("-c,--count", ref);
    args = {"--count=false"};
    run();
    CHECK(app.count("-c") == 1u);
    CHECK(app.count("--count") == 1u);
    CHECK(ref == -1);

    CHECK(!flg->check_fname("c"));
    args = {"--count=0"};
    run();
    CHECK(app.count("-c") == 1u);
    CHECK(app.count("--count") == 1u);
    CHECK(ref == 0);

    args = {"--count=happy"};
    CHECK_THROWS_AS(run(), CLI::ConversionError);
}

TEST_CASE_METHOD(TApp, "FlagNegation", "[app]") {
    int ref{0};
    auto *flg = app.add_flag("-c,--count,--ncount{false}", ref);
    args = {"--count", "-c", "--ncount"};
    CHECK(!flg->check_fname("count"));
    CHECK(flg->check_fname("ncount"));
    run();
    CHECK(app.count("-c") == 3u);
    CHECK(app.count("--count") == 3u);
    CHECK(app.count("--ncount") == 3u);
    CHECK(ref == 1);
}

TEST_CASE_METHOD(TApp, "FlagNegationShortcutNotation", "[app]") {
    int ref{0};
    app.add_flag("-c,--count{true},!--ncount", ref);
    args = {"--count=TRUE", "-c", "--ncount"};
    run();
    CHECK(app.count("-c") == 3u);
    CHECK(app.count("--count") == 3u);
    CHECK(app.count("--ncount") == 3u);
    CHECK(ref == 1);
}

TEST_CASE_METHOD(TApp, "FlagNegationShortcutNotationInvalid", "[app]") {
    int ref{0};
    app.add_flag("-c,--count,!--ncount", ref);
    args = {"--ncount=happy"};
    CHECK_THROWS_AS(run(), CLI::ConversionError);
}

TEST_CASE_METHOD(TApp, "OneString", "[app]") {
    std::string str;
    app.add_option("-s,--string", str);
    args = {"--string", "mystring"};
    run();
    CHECK(app.count("-s") == 1u);
    CHECK(app.count("--string") == 1u);
    CHECK("mystring" == str);
}

TEST_CASE_METHOD(TApp, "OneWideString", "[app]") {
    std::wstring str;
    app.add_option("-s,--string", str);
    args = {"--string", "mystring"};
    run();
    CHECK(app.count("-s") == 1u);
    CHECK(app.count("--string") == 1u);
    CHECK(L"mystring" == str);
}

TEST_CASE_METHOD(TApp, "OneStringWideInput", "[app][unicode]") {
    std::string str;
    app.add_option("-s,--string", str);

    std::array<const wchar_t *, 3> cmdline{{L"app", L"--string", L"mystring"}};
    app.parse(static_cast<int>(cmdline.size()), cmdline.data());

    CHECK(app.count("-s") == 1u);
    CHECK(app.count("--string") == 1u);
    CHECK("mystring" == str);
}

TEST_CASE_METHOD(TApp, "OneStringWindowsStyle", "[app]") {
    std::string str;
    app.add_option("-s,--string", str);
    args = {"/string", "mystring"};
    app.allow_windows_style_options();
    run();
    CHECK(app.count("-s") == 1u);
    CHECK(app.count("--string") == 1u);
    CHECK("mystring" == str);
}

TEST_CASE_METHOD(TApp, "OneStringSingleStringInput", "[app]") {
    std::string str;
    app.add_option("-s,--string", str);

    app.parse("--string mystring");
    CHECK(app.count("-s") == 1u);
    CHECK(app.count("--string") == 1u);
    CHECK("mystring" == str);
}

TEST_CASE_METHOD(TApp, "OneStringSingleWideStringInput", "[app][unicode]") {
    std::string str;
    app.add_option("-s,--string", str);

    app.parse(L"--string mystring");
    CHECK(app.count("-s") == 1u);
    CHECK(app.count("--string") == 1u);
    CHECK("mystring" == str);
}

TEST_CASE_METHOD(TApp, "OneStringEqualVersion", "[app]") {
    std::string str;
    app.add_option("-s,--string", str);
    args = {"--string=mystring"};
    run();
    CHECK(app.count("-s") == 1u);
    CHECK(app.count("--string") == 1u);
    CHECK("mystring" == str);
}

TEST_CASE_METHOD(TApp, "EmptyAttachedString", "[app]") {
    std::string title{"initial"};
    bool dry_run{false};
    app.add_option("--title", title);
    app.add_flag("--dry-run", dry_run);

    SECTION("followed by a flag") {
        args = {"--title=", "--dry-run"};
        run();
        CHECK(title.empty());
        CHECK(dry_run);
    }
    SECTION("last argument") {
        args = {"--title="};
        run();
        CHECK(title.empty());
    }
    SECTION("without an equals sign") {
        args = {"--title", "--dry-run"};
        run();
        CHECK(title == "--dry-run");
        CHECK_FALSE(dry_run);
    }
}

TEST_CASE_METHOD(TApp, "OneStringEqualVersionWindowsStyle", "[app]") {
    std::string str;
    app.add_option("-s,--string", str);
    args = {"/string:mystring"};
    app.allow_windows_style_options();
    run();
    CHECK(app.count("-s") == 1u);
    CHECK(app.count("--string") == 1u);
    CHECK("mystring" == str);
}

TEST_CASE_METHOD(TApp, "OneStringEqualVersionSingleString", "[app]") {
    std::string str;
    app.add_option("-s,--string", str);
    app.parse("--string=mystring");
    CHECK(app.count("-s") == 1u);
    CHECK(app.count("--string") == 1u);
    CHECK("mystring" == str);
}

TEST_CASE_METHOD(TApp, "OneStringEqualVersionSingleStringQuoted", "[app]") {
    std::string str;
    app.add_option("-s,--string", str);
    app.parse(R"raw(--string="this is my quoted string")raw");
    CHECK(app.count("-s") == 1u);
    CHECK(app.count("--string") == 1u);
    CHECK("this is my quoted string" == str);
}

TEST_CASE_METHOD(TApp, "OneStringEqualVersionSingleStringQuotedMultiple", "[app]") {
    std::string str, str2, str3;
    app.add_option("-s,--string", str);
    app.add_option("-t,--tstr", str2);
    app.add_option("-m,--mstr", str3);
    app.parse(R"raw(--string="this is my quoted string" -t 'qstring 2' -m=`"quoted string"`)raw");
    CHECK("this is my quoted string" == str);
    CHECK("qstring 2" == str2);
    CHECK("\"quoted string\"" == str3);
}

TEST_CASE_METHOD(TApp, "OneStringEqualVersionSingleStringEmbeddedEqual", "[app]") {
    std::string str, str2, str3;
    app.add_option("-s,--string", str);
    app.add_option("-t,--tstr", str2);
    app.add_option("-m,--mstr", str3);
    app.parse(R"raw(--string="app=\"test1 b\" test2=\"frogs\"" -t 'qstring 2' -m=`"quoted string"`)raw");
    CHECK("app=\"test1 b\" test2=\"frogs\"" == str);
    CHECK("qstring 2" == str2);
    CHECK("\"quoted string\"" == str3);

    app.parse(R"raw(--string="app='test1 b' test2='frogs'" -t 'qstring 2' -m=`"quoted string"`)raw");
    CHECK("app='test1 b' test2='frogs'" == str);
    CHECK("qstring 2" == str2);
    CHECK("\"quoted string\"" == str3);
}

TEST_CASE_METHOD(TApp, "OneStringEqualVersionSingleStringEmbeddedEqualWindowsStyle", "[app]") {
    std::string str, str2, str3;
    app.add_option("-s,--string", str);
    app.add_option("-t,--tstr", str2);
    app.add_option("--mstr", str3);
    app.allow_windows_style_options();
    app.parse(R"raw(/string:"app:\"test1 b\" test2:\"frogs\"" /t 'qstring 2' /mstr:`"quoted string"`)raw");
    CHECK("app:\"test1 b\" test2:\"frogs\"" == str);
    CHECK("qstring 2" == str2);
    CHECK("\"quoted string\"" == str3);

    app.parse(R"raw(/string:"app:'test1 b' test2:'frogs'" /t 'qstring 2' /mstr:`"quoted string"`)raw");
    CHECK("app:'test1 b' test2:'frogs'" == str);
    CHECK("qstring 2" == str2);
    CHECK("\"quoted string\"" == str3);
}

TEST_CASE_METHOD(TApp, "OneStringEqualVersionSingleStringQuotedMultipleMixedStyle", "[app]") {
    std::string str, str2, str3;
    app.add_option("-s,--string", str);
    app.add_option("-t,--tstr", str2);
    app.add_option("-m,--mstr", str3);
    app.allow_windows_style_options();
    app.parse(R"raw(/string:"this is my quoted string" /t 'qstring 2' -m=`"quoted string"`)raw");
    CHECK("this is my quoted string" == str);
    CHECK("qstring 2" == str2);
    CHECK("\"quoted string\"" == str3);
}

TEST_CASE_METHOD(TApp, "OneStringEqualVersionSingleStringQuotedMultipleInMiddle", "[app]") {
    std::string str, str2, str3;
    app.add_option("-s,--string", str);
    app.add_option("-t,--tstr", str2);
    app.add_option("-m,--mstr", str3);
    app.parse(R"raw(--string="this is my quoted string" -t "qst\"ring 2" -m=`"quoted string"`)raw");
    CHECK("this is my quoted string" == str);
    CHECK("qst\"ring 2" == str2);
    CHECK("\"quoted string\"" == str3);
}

TEST_CASE_METHOD(TApp, "OneStringEqualVersionSingleStringQuotedEscapedCharacters", "[app]") {
    std::string str, str2, str3;
    app.add_option("-s,--string", str);
    app.add_option("-t,--tstr", str2);
    app.add_option("-m,--mstr", str3);
    app.parse(R"raw(--string="this is my \n\"quoted\" string" -t 'qst\ring 2' -m=`"quoted\n string"`)raw");
    CHECK("this is my \n\"quoted\" string" == str);  // escaped
    CHECK("qst\\ring 2" == str2);                    // literal
    CHECK("\"quoted\\n string\"" == str3);           // double quoted literal
}

TEST_CASE_METHOD(TApp, "OneStringEqualVersionSingleStringQuotedMultipleWithEqual", "[app]") {
    std::string str, str2, str3, str4;
    app.add_option("-s,--string", str);
    app.add_option("-t,--tstr", str2);
    app.add_option("-m,--mstr", str3);
    app.add_option("-j,--jstr", str4);
    app.parse(R"raw(--string="this is my quoted string" -t 'qstring 2' -m=`"quoted string"` --jstr=Unquoted)raw");
    CHECK("this is my quoted string" == str);
    CHECK("qstring 2" == str2);
    CHECK("\"quoted string\"" == str3);
    CHECK("Unquoted" == str4);
}

TEST_CASE_METHOD(TApp, "OneStringEqualVersionSingleStringQuotedMultipleWithEqualAndProgram", "[app]") {
    std::string str, str2, str3, str4;
    app.add_option("-s,--string", str);
    app.add_option("-t,--tstr", str2);
    app.add_option("-m,--mstr", str3);
    app.add_option("-j,--jstr", str4);
    app.parse(
        R"raw(program --string="this is my quoted string" -t 'qstring 2' -m=`"quoted string"` --jstr=Unquoted)raw",
        true);
    CHECK("this is my quoted string" == str);
    CHECK("qstring 2" == str2);
    CHECK("\"quoted string\"" == str3);
    CHECK("Unquoted" == str4);
}

TEST_CASE_METHOD(TApp, "OneStringFlagLike", "[app]") {
    std::string str{"something"};
    app.add_option("-s,--string", str)->expected(0, 1);
    args = {"--string"};
    run();
    CHECK(app.count("-s") == 1u);
    CHECK(app.count("--string") == 1u);
    CHECK(str.empty());
}

TEST_CASE_METHOD(TApp, "SmallFloatingPointDefaultVal", "[app]") {
    double value = 0.0;

    auto *opt = app.add_option("--value", value);

    opt->default_val(1e-8);

    run();

    CHECK(value == Approx(1e-8));
}

TEST_CASE_METHOD(TApp, "OneIntFlagLike", "[app]") {
    int val{0};
    auto *opt = app.add_option("-i", val)->expected(0, 1);
    args = {"-i"};
    run();
    CHECK(app.count("-i") == 1u);
    opt->default_str("7");
    run();
    CHECK(7 == val);

    opt->default_val(9);
    run();
    CHECK(9 == val);
}

TEST_CASE_METHOD(TApp, "SmallFloatDefaultVal", "[app]") {
    float value = 0.0f;
    auto *opt = app.add_option("--value", value);
    opt->default_val(1e-7f);
    run();
    CHECK(value == Approx(1e-7f));
}

TEST_CASE_METHOD(TApp, "SmallFloatingPointPairDefault", "[app]") {
    std::pair<double, double> p{0.0, 0.0};
    auto *opt = app.add_option("--pair", p)->expected(0, 2);
    std::pair<double, double> pdef{1e-8, 2e-8};
    opt->default_val(pdef);
    run();
    CHECK(p.first == Approx(1e-8));
    CHECK(p.second == Approx(2e-8));
}

TEST_CASE_METHOD(TApp, "SmallFloatingPointVectorDefault", "[app]") {
    std::vector<double> v;
    auto *opt = app.add_option("--vec", v)->expected(-2);
    std::vector<double> vdef{1e-8, 2e-8};
    opt->default_val(vdef);
    run();
    REQUIRE(v.size() == 2);
    CHECK(v[0] == Approx(1e-8));
    CHECK(v[1] == Approx(2e-8));
}

TEST_CASE_METHOD(TApp, "PairDefault", "[app]") {
    std::pair<double, std::string> pr{57.5, "test"};
    auto *opt = app.add_option("-i", pr)->expected(0, 2);
    args = {"-i"};
    run();
    CHECK(app.count("-i") == 1u);

    std::pair<double, std::string> pr2{92.5, "t2"};
    opt->default_val(pr2);
    run();
    CHECK(pr == pr2);
}

TEST_CASE_METHOD(TApp, "TupleDefault", "[app]") {
    std::tuple<double, std::string, int, std::string> pr{57.5, "test", 5, "total"};
    auto *opt = app.add_option("-i", pr)->expected(0, 4);
    args = {"-i"};
    run();
    CHECK(app.count("-i") == 1u);

    std::tuple<double, std::string, int, std::string> pr2{99.5, "test2", 87, "total3"};
    opt->default_val(pr2);
    run();
    CHECK(pr == pr2);
}

TEST_CASE_METHOD(TApp, "TupleDefaultSingle", "[app]") {
    std::tuple<std::string> pr{"test_tuple"};
    auto *opt = app.add_option("-i", pr)->expected(0, 1);
    args = {"-i"};
    run();
    CHECK(app.count("-i") == 1u);

    std::tuple<std::string> pr2{"total3"};
    opt->default_val(pr2);
    run();
    CHECK(pr == pr2);
}

TEST_CASE_METHOD(TApp, "TupleComplex", "[app]") {
    std::tuple<double, std::string, int, std::pair<std::string, std::string>> pr{57.5, "test", 5, {"total", "total2"}};
    auto *opt = app.add_option("-i", pr)->expected(0, 4);
    args = {"-i"};
    run();
    CHECK(app.count("-i") == 1u);

    std::tuple<double, std::string, int, std::pair<std::string, std::string>> pr2{
        99.5, "test2", 87, {"total3", "total4"}};
    opt->default_val(pr2);
    run();
    CHECK(pr == pr2);
}

TEST_CASE_METHOD(TApp, "invalidDefault", "[app]") {
    int pr{5};
    auto *opt = app.add_option("-i", pr)
                    ->expected(1)
                    ->multi_option_policy(CLI::MultiOptionPolicy::Throw)
                    ->delimiter(',')
                    ->force_callback();
    CHECK_THROWS(opt->default_val("4,6,2,8"));
}

TEST_CASE_METHOD(TApp, "TogetherInt", "[app]") {
    int i{0};
    app.add_option("-i,--int", i);
    args = {"-i4"};
    run();
    CHECK(app.count("--int") == 1u);
    CHECK(app.count("-i") == 1u);
    CHECK(4 == i);
    CHECK("4" == app["-i"]->as<std::string>());
    CHECK(4.0 == app["--int"]->as<double>());
}

TEST_CASE_METHOD(TApp, "SepInt", "[app]") {
    int i{0};
    app.add_option("-i,--int", i);
    args = {"-i", "4"};
    run();
    CHECK(app.count("--int") == 1u);
    CHECK(app.count("-i") == 1u);
    CHECK(4 == i);
}

TEST_CASE_METHOD(TApp, "DefaultStringAgain", "[app]") {
    std::string str = "previous";
    app.add_option("-s,--string", str);
    run();
    CHECK(app.count("-s") == 0u);
    CHECK(app.count("--string") == 0u);
    CHECK("previous" == str);
}

TEST_CASE_METHOD(TApp, "DefaultStringAgainEmpty", "[app]") {
    std::string str = "previous";
    app.add_option("-s,--string", str);
    app.parse("   ");
    CHECK(app.count("-s") == 0u);
    CHECK(app.count("--string") == 0u);
    CHECK("previous" == str);
}

TEST_CASE_METHOD(TApp, "DualOptions", "[app]") {

    std::string str = "previous";
    std::vector<std::string> vstr = {"previous"};
    std::vector<std::string> ans = {"one", "two"};
    app.add_option("-s,--string", str);
    app.add_option("-v,--vector", vstr);

    args = {"--vector=one", "--vector=two"};
    run();
    CHECK(vstr == ans);

    args = {"--string=one", "--string=two"};
    CHECK_THROWS_AS(run(), CLI::ArgumentMismatch);
}

TEST_CASE_METHOD(TApp, "LotsOfFlags", "[app]") {

    app.add_flag("-a");
    app.add_flag("-A");
    app.add_flag("-b");

    args = {"-a", "-b", "-aA"};
    run();
    CHECK(app.count("-a") == 2u);
    CHECK(app.count("-b") == 1u);
    CHECK(app.count("-A") == 1u);
    CHECK(4u == app.count_all());
}

TEST_CASE_METHOD(TApp, "NumberFlags", "[app]") {

    int val{0};
    app.add_flag("-1{1},-2{2},-3{3},-4{4},-5{5},-6{6}, -7{7}, -8{8}, -9{9}", val);

    args = {"-7"};
    run();
    CHECK(app.count("-1") == 1u);
    CHECK(7 == val);
}

TEST_CASE_METHOD(TApp, "doubleDashH", "[app]") {

    int val{0};
    // test you can add a --h option and it doesn't conflict with the help
    CHECK_NOTHROW(app.add_flag("--h", val));

    auto *topt = app.add_flag("-t");
    CHECK_THROWS_AS(app.add_flag("--t"), CLI::OptionAlreadyAdded);
    topt->configurable(false);
    CHECK_NOTHROW(app.add_flag("--t"));
}

TEST_CASE_METHOD(TApp, "DisableFlagOverrideTest", "[app]") {

    int val{0};
    auto *opt = app.add_flag("--1{1},--2{2},--3{3},--4{4},--5{5},--6{6}, --7{7}, --8{8}, --9{9}", val);
    CHECK(!opt->get_disable_flag_override());
    opt->disable_flag_override();
    args = {"--7=5"};
    CHECK_THROWS_AS(run(), CLI::ArgumentMismatch);
    CHECK(opt->get_disable_flag_override());
    opt->disable_flag_override(false);
    CHECK(!opt->get_disable_flag_override());
    CHECK_NOTHROW(run());
    CHECK(5 == val);
    opt->disable_flag_override();
    args = {"--7=7"};
    CHECK_NOTHROW(run());
}

TEST_CASE_METHOD(TApp, "LotsOfFlagsSingleString", "[app]") {

    app.add_flag("-a");
    app.add_flag("-A");
    app.add_flag("-b");

    app.parse("-a -b -aA");
    CHECK(app.count("-a") == 2u);
    CHECK(app.count("-b") == 1u);
    CHECK(app.count("-A") == 1u);
}

TEST_CASE_METHOD(TApp, "LotsOfFlagsSingleStringExtraSpace", "[app]") {

    app.add_flag("-a");
    app.add_flag("-A");
    app.add_flag("-b");

    app.parse("  -a    -b    -aA   ");
    CHECK(app.count("-a") == 2u);
    CHECK(app.count("-b") == 1u);
    CHECK(app.count("-A") == 1u);
}

TEST_CASE_METHOD(TApp, "SingleArgVector", "[app]") {

    std::vector<std::string> channels;
    std::vector<std::string> iargs;
    std::string path;
    app.add_option("-c", channels)->type_size(1)->allow_extra_args(false);
    app.add_option("args", iargs);
    app.add_option("-p", path);

    app.parse("-c t1 -c t2 -c t3 a1 a2 a3 a4 -p happy");
    CHECK(channels.size() == 3u);
    CHECK(iargs.size() == 4u);
    CHECK("happy" == path);

    app.parse("-c t1 a1 -c t2 -c t3 a2 a3 a4 -p happy");
    CHECK(channels.size() == 3u);
    CHECK(iargs.size() == 4u);
    CHECK("happy" == path);
}

TEST_CASE_METHOD(TApp, "StrangeOptionNames", "[app]") {
    app.add_option("-:");
    app.add_option("--t\tt");
    app.add_option("--{}");
    app.add_option("--:)");
    CHECK_THROWS_AS(app.add_option("--t t"), CLI::ConstructionError);
    args = {"-:)", "--{}", "5"};
    run();
    CHECK(app.count("-:") == 1u);
    CHECK(app.count("--{}") == 1u);
    CHECK(app["-:"]->as<char>() == ')');
    CHECK(app["--{}"]->as<int>() == 5);
}

TEST_CASE_METHOD(TApp, "singledash", "[app]") {
    app.add_option("-t");
    try {
        app.add_option("-test");
    } catch(const CLI::BadNameString &e) {
        std::string str = e.what();
        CHECK_THAT(str, Contains("2 dashes"));
        CHECK_THAT(str, Contains("-test"));
    } catch(...) {
        CHECK(false);
    }
    try {
        app.add_option("-!");
    } catch(const CLI::BadNameString &e) {
        std::string str = e.what();
        CHECK_THAT(str, Contains("one char"));
        CHECK_THAT(str, Contains("-!"));
    } catch(...) {
        CHECK(false);
    }
    app.allow_non_standard_option_names();
    try {
        app.add_option("-!I{am}bad");
    } catch(const CLI::BadNameString &e) {
        std::string str = e.what();
        CHECK_THAT(str, Contains("!I{am}bad"));
    } catch(...) {
        CHECK(false);
    }
}

TEST_CASE_METHOD(TApp, "FlagLikeOption", "[app]") {
    bool val{false};
    auto *opt = app.add_option("--flag", val)->type_size(0)->default_str("true");
    args = {"--flag"};
    run();
    CHECK(app.count("--flag") == 1u);
    CHECK(val);
    val = false;
    opt->type_size(0, 0);  // should be the same as above
    CHECK(0 == opt->get_type_size_min());
    CHECK(0 == opt->get_type_size_max());
    run();
    CHECK(app.count("--flag") == 1u);
    CHECK(val);
}

TEST_CASE_METHOD(TApp, "FlagLikeIntOption", "[app]") {
    int val{-47};
    auto *opt = app.add_option("--flag", val)->expected(0, 1);
    // normally some default value should be set, but this test is for some paths in the validators checks to skip
    // validation on empty string if nothing is expected
    opt->check(CLI::PositiveNumber);
    args = {"--flag"};
    CHECK(opt->as<std::string>().empty());
    run();
    CHECK(app.count("--flag") == 1u);
    CHECK(-47 != val);
    args = {"--flag", "12"};
    run();

    CHECK(12 == val);
    args.clear();
    run();
    CHECK(opt->as<std::string>().empty());
}

TEST_CASE_METHOD(TApp, "BoolOnlyFlag", "[app]") {
    bool bflag{false};
    app.add_flag("-b", bflag)->multi_option_policy(CLI::MultiOptionPolicy::Throw);

    args = {"-b"};
    REQUIRE_NOTHROW(run());
    CHECK(bflag);

    args = {"-b", "-b"};
    CHECK_THROWS_AS(run(), CLI::ArgumentMismatch);
}

TEST_CASE_METHOD(TApp, "ShortOpts", "[app]") {

    std::uint64_t funnyint{0};
    std::string someopt;
    app.add_flag("-z", funnyint);
    app.add_option("-y", someopt);

    args = {
        "-zzyzyz",
    };

    run();

    CHECK(app.count("-z") == 2u);
    CHECK(app.count("-y") == 1u);
    CHECK(funnyint == std::uint64_t{2});
    CHECK(someopt == "zyz");
    CHECK(3u == app.count_all());
}

TEST_CASE_METHOD(TApp, "TwoParamTemplateOpts", "[app]") {

    double funnyint{0.0};
    auto *opt = app.add_option<double, unsigned int>("-y", funnyint);

    args = {"-y", "32"};

    run();

    CHECK(funnyint == 32.0);

    args = {"-y", "32.3"};
    CHECK_THROWS_AS(run(), CLI::ConversionError);

    args = {"-y", "-19"};
    CHECK_THROWS_AS(run(), CLI::ConversionError);

    opt->capture_default_str();
    CHECK(opt->get_default_str().empty());
}

TEST_CASE_METHOD(TApp, "DefaultOpts", "[app]") {

    int i{3};
    std::string s = "HI";

    app.add_option("-i,i", i);
    app.add_option("-s,s", s)->capture_default_str();  //  Used to be different

    args = {"-i2", "9"};

    run();

    CHECK(app.count("i") == 1u);
    CHECK(app.count("-s") == 1u);
    CHECK(i == 2);
    CHECK(s == "9");
}

TEST_CASE_METHOD(TApp, "TakeLastOpt", "[app]") {

    std::string str;
    app.add_option("--str", str)->multi_option_policy(CLI::MultiOptionPolicy::TakeLast);

    args = {"--str=one", "--str=two"};

    run();

    CHECK("two" == str);
}

TEST_CASE_METHOD(TApp, "TakeLastOpt2", "[app]") {

    std::string str;
    app.add_option("--str", str)->take_last();

    args = {"--str=one", "--str=two"};

    run();

    CHECK("two" == str);
}

TEST_CASE_METHOD(TApp, "TakeFirstOpt", "[app]") {

    std::string str;
    app.add_option("--str", str)->multi_option_policy(CLI::MultiOptionPolicy::TakeFirst);

    args = {"--str=one", "--str=two"};

    run();

    CHECK("one" == str);
}

TEST_CASE_METHOD(TApp, "TakeFirstOpt2", "[app]") {

    std::string str;
    app.add_option("--str", str)->take_first();

    args = {"--str=one", "--str=two"};

    run();

    CHECK("one" == str);
}

TEST_CASE_METHOD(TApp, "JoinOpt", "[app]") {

    std::string str;
    app.add_option("--str", str)->multi_option_policy(CLI::MultiOptionPolicy::Join);

    args = {"--str=one", "--str=two"};

    run();

    CHECK("one\ntwo" == str);
}

TEST_CASE_METHOD(TApp, "SumOpt", "[app]") {

    int val = 0;
    app.add_option("--val", val)->multi_option_policy(CLI::MultiOptionPolicy::Sum);

    args = {"--val=1", "--val=4"};

    run();

    CHECK(5 == val);
}

TEST_CASE_METHOD(TApp, "SumOptFloat", "[app]") {

    double val = NAN;
    app.add_option("--val", val)->multi_option_policy(CLI::MultiOptionPolicy::Sum);

    args = {"--val=1.3", "--val=-0.7"};

    run();

    CHECK(std::fabs(0.6 - val) <= std::numeric_limits<double>::epsilon());
}

TEST_CASE_METHOD(TApp, "SumOptString", "[app]") {

    std::string val;
    app.add_option("--val", val)->multi_option_policy(CLI::MultiOptionPolicy::Sum);

    args = {"--val=i", "--val=2"};

    run();

    CHECK("i2" == val);
}

TEST_CASE_METHOD(TApp, "SumOptClearResetsProc", "[app]") {
    // Regression test: Option::clear() must also clear proc_results_ so that
    // a subsequent parse is not contaminated by a previous run's processed values.
    int val = 0;
    auto *opt = app.add_option("--val", val)->multi_option_policy(CLI::MultiOptionPolicy::Sum);

    args = {"--val=2", "--val=3"};
    run();
    CHECK(5 == val);

    opt->clear();
    opt->add_result("7");
    (void)opt->as<int>();  // triggers reduction into proc_results_
    CHECK(7 == opt->as<int>());
}

TEST_CASE_METHOD(TApp, "ReverseOpt", "[app]") {

    std::vector<std::string> val;
    auto *opt1 = app.add_option("--val", val)->multi_option_policy(CLI::MultiOptionPolicy::Reverse);

    args = {"--val=string1", "--val=string2", "--val", "string3", "string4"};

    run();

    CHECK(val.size() == 4U);

    CHECK(val.front() == "string4");
    CHECK(val.back() == "string1");

    opt1->expected(1, 2);
    run();
    CHECK(val.size() == 2U);

    CHECK(val.front() == "string4");
    CHECK(val.back() == "string3");
    CHECK(opt1->get_multi_option_policy() == CLI::MultiOptionPolicy::Reverse);
}

TEST_CASE_METHOD(TApp, "ReverseOptIndexedValidator", "[app]") {
    std::vector<int> vals;
    auto *opt = app.add_option("--val", vals)->multi_option_policy(CLI::MultiOptionPolicy::Reverse);
    opt->check(CLI::PositiveNumber.application_index(0));
    opt->check((!CLI::PositiveNumber).application_index(1));

    args = {"--val=5", "--val=-2"};
    CHECK_THROWS_AS(run(), CLI::ValidationError);

    args = {"--val=-2", "--val=5"};
    CHECK_NOTHROW(run());
    CHECK(vals == std::vector<int>({5, -2}));

    opt->expected(1, 2);
    opt->check(CLI::PositiveNumber.application_index(2));
    args = {"--val", "-9", "-2", "5"};
    CHECK_NOTHROW(run());
    CHECK(vals == std::vector<int>({5, -2}));
}

TEST_CASE_METHOD(TApp, "ReverseOptIndexedGroups", "[app]") {
    std::vector<std::vector<int>> vals;
    auto *opt = app.add_option("--val", vals)->type_size(1, 3)->multi_option_policy(CLI::MultiOptionPolicy::Reverse);
    opt->check(CLI::PositiveNumber.application_index(0));

    args = {"--val", "-1", "2", "--val", "-3", "-4", "5"};
    CHECK_NOTHROW(run());
    CHECK(vals == std::vector<std::vector<int>>({{5, -4, -3}, {2, -1}}));
}

TEST_CASE_METHOD(TApp, "JoinOpt2", "[app]") {

    std::string str;
    app.add_option("--str", str)->join();

    args = {"--str=one", "--str=two"};

    run();

    CHECK("one\ntwo" == str);
}

TEST_CASE_METHOD(TApp, "TakeLastOptMulti", "[app]") {
    std::vector<int> vals;
    app.add_option("--long", vals)->expected(2)->take_last();

    args = {"--long", "1", "2", "3"};

    run();

    CHECK(std::vector<int>({2, 3}) == vals);
}

TEST_CASE_METHOD(TApp, "TakeLastOptMulti_alternative_path", "[app]") {
    std::vector<int> vals;
    app.add_option("--long", vals)->expected(2, -1)->take_last();

    args = {"--long", "1", "2", "3"};

    run();

    CHECK(std::vector<int>({2, 3}) == vals);
}

TEST_CASE_METHOD(TApp, "TakeLastOptMultiCheck", "[app]") {
    std::vector<int> vals;
    auto *opt = app.add_option("--long", vals)->expected(-2)->take_last();

    opt->check(CLI::Validator(CLI::PositiveNumber).application_index(0));
    opt->check((!CLI::PositiveNumber).application_index(1));
    args = {"--long", "-1", "2", "-3"};

    CHECK_NOTHROW(run());

    CHECK(std::vector<int>({2, -3}) == vals);
}

TEST_CASE_METHOD(TApp, "TakeFirstOptMulti", "[app]") {
    std::vector<int> vals;
    app.add_option("--long", vals)->expected(2)->take_first();

    args = {"--long", "1", "2", "3"};

    run();

    CHECK(std::vector<int>({1, 2}) == vals);
}

TEST_CASE_METHOD(TApp, "optionPriority", "[app]") {
    std::vector<int> results;
    auto *opt1 = app.add_flag_callback("-A", [&]() { results.push_back(1); });
    auto *opt2 = app.add_flag_callback("-B", [&]() { results.push_back(2); });
    auto *opt3 = app.add_flag_callback("-C", [&]() { results.push_back(3); });
    auto *opt4 = app.add_flag_callback("-D", [&]() { results.push_back(4); });
    auto *opt5 = app.add_flag_callback("-E", [&]() { results.push_back(5); });
    args = {"-A", "-B", "-C", "-D", "-E"};
    run();
    CHECK(std::vector<int>({1, 2, 3, 4, 5}) == results);
    results.clear();
    opt2->callback_priority(CLI::CallbackPriority::FirstPreHelp);
    run();
    CHECK(std::vector<int>({2, 1, 3, 4, 5}) == results);
    results.clear();
    opt4->callback_priority(CLI::CallbackPriority::Last);
    run();
    CHECK(std::vector<int>({2, 1, 3, 5, 4}) == results);
    results.clear();
    opt5->callback_priority(CLI::CallbackPriority::PreRequirementsCheck);
    run();
    CHECK(std::vector<int>({2, 5, 1, 3, 4}) == results);
    results.clear();

    args = {"-A", "-B", "-C", "-D", "-E", "--help"};
    CHECK_THROWS(run());
    CHECK(std::vector<int>({2}) == results);
    results.clear();

    app.get_help_ptr()->callback_priority(CLI::CallbackPriority::Normal);
    CHECK_THROWS(run());
    CHECK(std::vector<int>({2, 5}) == results);
    results.clear();

    app.get_help_ptr()->callback_priority(CLI::CallbackPriority::Last);
    CHECK_THROWS(run());
    CHECK(std::vector<int>({2, 5, 1, 3}) == results);
    results.clear();
    opt3->excludes(opt1);
    args = {"-A", "-B", "-C", "-D", "-E"};

    CHECK_THROWS(run());
    CHECK(std::vector<int>({2, 5}) == results);
}

TEST_CASE_METHOD(TApp, "ComplexOptMulti", "[app]") {
    std::complex<double> val;
    app.add_option("--long", val)->take_first()->allow_extra_args();

    args = {"--long", "1", "2", "3", "4"};

    run();

    CHECK(1 == Approx(val.real()));
    CHECK(2 == Approx(val.imag()));
}

TEST_CASE_METHOD(TApp, "MissingValueNonRequiredOpt", "[app]") {
    int count{0};
    app.add_option("-c,--count", count);

    args = {"-c"};
    CHECK_THROWS_AS(run(), CLI::ArgumentMismatch);

    args = {"--count"};
    CHECK_THROWS_AS(run(), CLI::ArgumentMismatch);
}

TEST_CASE_METHOD(TApp, "MissingValueMoreThan", "[app]") {
    std::vector<int> vals1;
    std::vector<int> vals2;
    app.add_option("-v", vals1)->expected(-2);
    app.add_option("--vals", vals2)->expected(-2);

    args = {"-v", "2"};
    CHECK_THROWS_AS(run(), CLI::ArgumentMismatch);

    args = {"--vals", "4"};
    CHECK_THROWS_AS(run(), CLI::ArgumentMismatch);
}

TEST_CASE_METHOD(TApp, "NoMissingValueMoreThan", "[app]") {
    std::vector<int> vals1;
    std::vector<int> vals2;
    app.add_option("-v", vals1)->expected(-2);
    app.add_option("--vals", vals2)->expected(-2);

    args = {"-v", "2", "3", "4"};
    run();
    CHECK(std::vector<int>({2, 3, 4}) == vals1);

    args = {"--vals", "2", "3", "4"};
    run();
    CHECK(std::vector<int>({2, 3, 4}) == vals2);
}

TEST_CASE_METHOD(TApp, "NotRequiredOptsSingle", "[app]") {

    std::string str;
    app.add_option("--str", str);

    args = {"--str"};

    CHECK_THROWS_AS(run(), CLI::ArgumentMismatch);
}

TEST_CASE_METHOD(TApp, "NotRequiredOptsSingleShort", "[app]") {

    std::string str;
    app.add_option("-s", str);

    args = {"-s"};

    CHECK_THROWS_AS(run(), CLI::ArgumentMismatch);
}

TEST_CASE_METHOD(TApp, "RequiredOptsSingle", "[app]") {

    std::string str;
    app.add_option("--str", str)->required();

    args = {"--str"};

    CHECK_THROWS_AS(run(), CLI::ArgumentMismatch);
}

TEST_CASE_METHOD(TApp, "RequiredOptsSingleShort", "[app]") {

    std::string str;
    app.add_option("-s", str)->required();

    args = {"-s"};

    CHECK_THROWS_AS(run(), CLI::ArgumentMismatch);
}

TEST_CASE_METHOD(TApp, "RequiredOptsDouble", "[app]") {

    std::vector<std::string> strs;
    app.add_option("--str", strs)->required()->expected(2);

    args = {"--str", "one"};

    CHECK_THROWS_AS(run(), CLI::ArgumentMismatch);

    args = {"--str", "one", "two"};

    run();

    CHECK(std::vector<std::string>({"one", "two"}) == strs);
}

TEST_CASE_METHOD(TApp, "emptyVectorReturn", "[app]") {

    std::vector<std::string> strs;
    std::vector<std::string> strs2;
    std::vector<std::string> strs3;
    auto *opt1 = app.add_option("--str", strs)->required()->expected(0, 2);
    app.add_option("--str3", strs3)->expected(1, 3);
    app.add_option("--str2", strs2);
    args = {"--str"};

    CHECK_NOTHROW(run());
    CHECK(std::vector<std::string>({""}) == strs);
    args = {"--str", "one", "two"};

    run();

    CHECK(std::vector<std::string>({"one", "two"}) == strs);

    args = {"--str", "{}", "--str2", "{}"};

    run();

    CHECK(strs.empty());
    CHECK(std::vector<std::string>{"{}"} == strs2);
    opt1->default_str("{}");
    args = {"--str"};

    CHECK_NOTHROW(run());
    CHECK(strs.empty());
    opt1->required(false);
    args = {"--str3", "{}"};

    CHECK_NOTHROW(run());
    CHECK_FALSE(strs3.empty());
}

TEST_CASE_METHOD(TApp, "emptyVectorReturnReduce", "[app]") {

    std::vector<std::string> strs;
    std::vector<std::string> strs2;
    std::vector<std::string> strs3;
    auto *opt1 = app.add_option("--str", strs)->required()->expected(0, 2);
    app.add_option("--str3", strs3)->expected(1, 3);
    app.add_option("--str2", strs2)->expected(1, 1)->take_first();
    args = {"--str"};

    CHECK_NOTHROW(run());
    CHECK(std::vector<std::string>({""}) == strs);
    args = {"--str", "one", "two"};

    run();

    CHECK(std::vector<std::string>({"one", "two"}) == strs);

    args = {"--str", "{}", "--str2", "{}", "test"};

    run();

    CHECK(strs.empty());
    CHECK(std::vector<std::string>{"{}"} == strs2);
    opt1->default_str("{}");
    args = {"--str"};

    CHECK_NOTHROW(run());
    CHECK(strs.empty());
    opt1->required(false);
    args = {"--str3", "{}"};

    CHECK_NOTHROW(run());
    CHECK_FALSE(strs3.empty());
}

TEST_CASE_METHOD(TApp, "RequiredOptsDoubleShort", "[app]") {

    std::vector<std::string> strs;
    app.add_option("-s", strs)->required()->expected(2);

    args = {"-s", "one"};

    CHECK_THROWS_AS(run(), CLI::ArgumentMismatch);

    args = {"-s", "one", "-s", "one", "-s", "one"};

    CHECK_THROWS_AS(run(), CLI::ArgumentMismatch);
}

TEST_CASE_METHOD(TApp, "RequiredOptsDoubleNeg", "[app]") {
    std::vector<std::string> strs;
    app.add_option("-s", strs)->required()->expected(-2);

    args = {"-s", "one"};

    CHECK_THROWS_AS(run(), CLI::ArgumentMismatch);

    args = {"-s", "one", "two", "-s", "three"};

    REQUIRE_NOTHROW(run());
    CHECK(std::vector<std::string>({"one", "two", "three"}) == strs);

    args = {"-s", "one", "two"};
    REQUIRE_NOTHROW(run());
    CHECK(std::vector<std::string>({"one", "two"}) == strs);
}

TEST_CASE_METHOD(TApp, "ExpectedRangeParam", "[app]") {

    app.add_option("-s")->required()->expected(2, 4);

    args = {"-s", "one"};

    CHECK_THROWS_AS(run(), CLI::ArgumentMismatch);

    args = {"-s", "one", "two"};

    CHECK_NOTHROW(run());

    args = {"-s", "one", "two", "three"};

    CHECK_NOTHROW(run());

    args = {"-s", "one", "two", "three", "four"};

    CHECK_NOTHROW(run());

    args = {"-s", "one", "two", "three", "four", "five"};

    CHECK_THROWS_AS(run(), CLI::ExtrasError);

    args = {"-s", "one", "two", "three", "four", "five", "six", "seven"};

    try {
        run();
        CHECK(false);
    } catch(const CLI::ExtrasError &err) {
        std::string message = err.what();
        auto fiveloc = message.find("five");
        auto sixloc = message.find("six");
        auto sevenloc = message.find("seven");
        CHECK(fiveloc < sixloc);
        CHECK(sixloc < sevenloc);
        CHECK(sevenloc != std::string::npos);
    }
}

TEST_CASE_METHOD(TApp, "ExpectedRangePositional", "[app]") {

    app.add_option("arg")->required()->expected(2, 4);

    args = {"one"};

    CHECK_THROWS_AS(run(), CLI::ArgumentMismatch);

    args = {"one", "two"};

    CHECK_NOTHROW(run());

    args = {"one", "two", "three"};

    CHECK_NOTHROW(run());

    args = {"one", "two", "three", "four"};

    CHECK_NOTHROW(run());

    args = {"one", "two", "three", "four", "five"};

    CHECK_THROWS_AS(run(), CLI::ExtrasError);
}

// This makes sure unlimited option priority is
// correct for space vs. no space #90
TEST_CASE_METHOD(TApp, "PositionalNoSpace", "[app]") {
    std::vector<std::string> options;
    std::string foo, bar;

    app.add_option("-O", options);
    app.add_option("foo", foo)->required();
    app.add_option("bar", bar)->required();

    args = {"-O", "Test", "param1", "param2"};
    run();

    CHECK(1u == options.size());
    CHECK("Test" == options.at(0));

    args = {"-OTest", "param1", "param2"};
    run();

    CHECK(1u == options.size());
    CHECK("Test" == options.at(0));
}

// Tests positionals at end
TEST_CASE_METHOD(TApp, "PositionalAtEnd", "[app]") {
    std::string options;
    std::string foo;

    app.add_option("-O", options);
    app.add_option("foo", foo);
    app.positionals_at_end();
    CHECK(app.get_positionals_at_end());
    args = {"-O", "Test", "param1"};
    run();

    CHECK("Test" == options);
    CHECK("param1" == foo);

    args = {"param2", "-O", "Test"};
    try {
        run();
        CHECK(false);
    } catch(const CLI::ExtrasError &err) {
        std::string message = err.what();
        auto oloc = message.find("-O");
        auto tloc = message.find("Test");
        CHECK(oloc < tloc);
    }
}

// Tests positionals at end
TEST_CASE_METHOD(TApp, "PositionalInjectSeparator", "[app]") {
    std::string options;
    std::vector<std::vector<std::string>> foo;

    app.add_option("-O", options);
    auto *fooopt = app.add_option("foo", foo);
    fooopt->inject_separator();
    args = {"test1", "-O", "Test", "test2"};
    run();

    CHECK("Test" == options);
    CHECK(foo.size() == 2U);
}

// Tests positionals at end
TEST_CASE_METHOD(TApp, "RequiredPositionals", "[app]") {
    std::vector<std::string> sources;
    std::string dest;
    app.add_option("src", sources);
    app.add_option("dest", dest)->required();
    app.positionals_at_end();

    args = {"1", "2", "3"};
    run();

    CHECK(2u == sources.size());
    CHECK("3" == dest);

    args = {"a"};
    sources.clear();
    run();

    CHECK(sources.empty());
    CHECK("a" == dest);
}

TEST_CASE_METHOD(TApp, "RequiredPositionalVector", "[app]") {
    std::string d1;
    std::string d2;
    std::string d3;
    std::vector<std::string> sources;

    app.add_option("dest1", d1);
    app.add_option("dest2", d2);
    app.add_option("dest3", d3);
    app.add_option("src", sources)->required();

    app.positionals_at_end();

    args = {"1", "2", "3"};
    run();

    CHECK(1u == sources.size());
    CHECK("1" == d1);
    CHECK("2" == d2);
    CHECK(d3.empty());
    args = {"a"};
    sources.clear();
    run();

    CHECK(1u == sources.size());
}

// Tests positionals at end
TEST_CASE_METHOD(TApp, "RequiredPositionalValidation", "[app]") {
    std::vector<std::string> sources;
    int dest = 0;  // required
    std::string d2;
    app.add_option("src", sources);
    app.add_option("dest", dest)->required()->check(CLI::PositiveNumber);
    app.add_option("dest2", d2)->required();
    app.positionals_at_end()->validate_positionals();

    args = {"1", "2", "string", "3"};
    run();

    CHECK(2u == sources.size());
    CHECK(3 == dest);
    CHECK("string" == d2);
}

TEST_CASE_METHOD(TApp, "PositionalNoSpaceLong", "[app]") {
    std::vector<std::string> options;
    std::string foo, bar;

    app.add_option("--option", options);
    app.add_option("foo", foo)->required();
    app.add_option("bar", bar)->required();

    args = {"--option", "Test", "param1", "param2"};
    run();

    CHECK(1u == options.size());
    CHECK("Test" == options.at(0));

    args = {"--option=Test", "param1", "param2"};
    run();

    CHECK(1u == options.size());
    CHECK("Test" == options.at(0));
}

TEST_CASE_METHOD(TApp, "RequiredOptsUnlimited", "[app]") {

    std::vector<std::string> strs;
    app.add_option("--str", strs)->required();

    args = {"--str"};
    CHECK_THROWS_AS(run(), CLI::ArgumentMismatch);

    args = {"--str", "one", "--str", "two"};
    run();
    CHECK(std::vector<std::string>({"one", "two"}) == strs);

    args = {"--str", "one", "two"};
    run();
    CHECK(std::vector<std::string>({"one", "two"}) == strs);

    // It's better to feed a hungry option than to feed allow_extras
    app.allow_extras();
    run();
    CHECK(std::vector<std::string>({"one", "two"}) == strs);
    CHECK(std::vector<std::string>({}) == app.remaining());

    app.allow_extras(false);
    std::vector<std::string> remain;
    auto *popt = app.add_option("positional", remain);
    run();
    CHECK(std::vector<std::string>({"one", "two"}) == strs);
    CHECK(remain.empty());

    args = {"--str", "one", "--", "two"};

    run();
    CHECK(std::vector<std::string>({"one"}) == strs);
    CHECK(std::vector<std::string>({"two"}) == remain);

    args = {"one", "--str", "two"};

    run();
    CHECK(std::vector<std::string>({"two"}) == strs);
    CHECK(std::vector<std::string>({"one"}) == remain);

    args = {"--str", "one", "two"};
    popt->required();
    run();
    CHECK(std::vector<std::string>({"one"}) == strs);
    CHECK(std::vector<std::string>({"two"}) == remain);
}

TEST_CASE_METHOD(TApp, "RequiredOptsUnlimitedShort", "[app]") {

    std::vector<std::string> strs;
    app.add_option("-s", strs)->required();

    args = {"-s"};
    CHECK_THROWS_AS(run(), CLI::ArgumentMismatch);

    args = {"-s", "one", "-s", "two"};
    run();
    CHECK(std::vector<std::string>({"one", "two"}) == strs);

    args = {"-s", "one", "two"};
    run();
    CHECK(std::vector<std::string>({"one", "two"}) == strs);

    // It's better to feed a hungry option than to feed allow_extras
    app.allow_extras();
    run();
    CHECK(std::vector<std::string>({"one", "two"}) == strs);
    CHECK(std::vector<std::string>({}) == app.remaining());

    app.allow_extras(false);
    std::vector<std::string> remain;
    app.add_option("positional", remain);
    run();
    CHECK(std::vector<std::string>({"one", "two"}) == strs);
    CHECK(remain.empty());

    args = {"-s", "one", "--", "two"};

    run();
    CHECK(std::vector<std::string>({"one"}) == strs);
    CHECK(std::vector<std::string>({"two"}) == remain);

    args = {"one", "-s", "two"};

    run();
    CHECK(std::vector<std::string>({"two"}) == strs);
    CHECK(std::vector<std::string>({"one"}) == remain);
}

TEST_CASE_METHOD(TApp, "OptsUnlimitedEnd", "[app]") {
    std::vector<std::string> strs;
    app.add_option("-s,--str", strs);
    app.allow_extras();

    args = {"one", "-s", "two", "three", "--", "four"};

    run();

    CHECK(std::vector<std::string>({"two", "three"}) == strs);
    CHECK(std::vector<std::string>({"one", "four"}) == app.remaining());
}

TEST_CASE_METHOD(TApp, "RequireOptPriority", "[app]") {

    std::vector<std::string> strs;
    app.add_option("--str", strs);
    std::vector<std::string> remain;
    app.add_option("positional", remain)->expected(2)->required();

    args = {"--str", "one", "two", "three"};
    run();

    CHECK(std::vector<std::string>({"one"}) == strs);
    CHECK(std::vector<std::string>({"two", "three"}) == remain);

    args = {"two", "three", "--str", "one", "four"};
    run();

    CHECK(std::vector<std::string>({"one", "four"}) == strs);
    CHECK(std::vector<std::string>({"two", "three"}) == remain);
}

TEST_CASE_METHOD(TApp, "RequireOptPriorityShort", "[app]") {

    std::vector<std::string> strs;
    app.add_option("-s", strs)->required();
    std::vector<std::string> remain;
    app.add_option("positional", remain)->expected(2)->required();

    args = {"-s", "one", "two", "three"};
    run();

    CHECK(std::vector<std::string>({"one"}) == strs);
    CHECK(std::vector<std::string>({"two", "three"}) == remain);

    args = {"two", "three", "-s", "one", "four"};
    run();

    CHECK(std::vector<std::string>({"one", "four"}) == strs);
    CHECK(std::vector<std::string>({"two", "three"}) == remain);
}

TEST_CASE_METHOD(TApp, "NotRequiredExpectedDouble", "[app]") {

    std::vector<std::string> strs;
    app.add_option("--str", strs)->expected(2);

    args = {"--str", "one"};

    CHECK_THROWS_AS(run(), CLI::ArgumentMismatch);
}

TEST_CASE_METHOD(TApp, "NotRequiredExpectedDoubleShort", "[app]") {

    std::vector<std::string> strs;
    app.add_option("-s", strs)->expected(2);

    args = {"-s", "one"};

    CHECK_THROWS_AS(run(), CLI::ArgumentMismatch);
}

TEST_CASE_METHOD(TApp, "RequiredFlags", "[app]") {
    app.add_flag("-a")->required();
    app.add_flag("-b")->mandatory();  // Alternate term

    CHECK_THROWS_AS(run(), CLI::RequiredError);

    args = {"-a"};
    CHECK_THROWS_AS(run(), CLI::RequiredError);

    args = {"-b"};
    CHECK_THROWS_AS(run(), CLI::RequiredError);

    args = {"-a", "-b"};
    run();
}

TEST_CASE_METHOD(TApp, "CallbackFlags", "[app]") {

    std::int64_t value{0};

    auto func = [&value](std::int64_t x) { value = x; };

    app.add_flag_function("-v", func);

    run();
    CHECK(0u == value);

    args = {"-v"};
    run();
    CHECK(1u == value);

    args = {"-vv"};
    run();
    CHECK(2u == value);

    CHECK_THROWS_AS(app.add_flag_function("hi", func), CLI::IncorrectConstruction);
}

TEST_CASE_METHOD(TApp, "CallbackFlagsFalse", "[app]") {
    std::int64_t value = 0;

    auto func = [&value](std::int64_t x) { value = x; };

    app.add_flag_function("-v,-f{false},--val,--fval{false}", func);

    run();
    CHECK(0 == value);

    args = {"-f"};
    run();
    CHECK(-1 == value);

    args = {"-vfv"};
    run();
    CHECK(1 == value);

    args = {"--fval"};
    run();
    CHECK(-1 == value);

    args = {"--fval=2"};
    run();
    CHECK(-2 == value);

    CHECK_THROWS_AS(app.add_flag_function("hi", func), CLI::IncorrectConstruction);
}

TEST_CASE_METHOD(TApp, "CallbackFlagsFalseShortcut", "[app]") {
    std::int64_t value = 0;

    auto func = [&value](std::int64_t x) { value = x; };

    app.add_flag_function("-v,!-f,--val,!--fval", func);

    run();
    CHECK(0 == value);

    args = {"-f"};
    run();
    CHECK(-1 == value);

    args = {"-vfv"};
    run();
    CHECK(1 == value);

    args = {"--fval"};
    run();
    CHECK(-1 == value);

    args = {"--fval=2"};
    run();
    CHECK(-2 == value);

    CHECK_THROWS_AS(app.add_flag_function("hi", func), CLI::IncorrectConstruction);
}

#if __cplusplus >= 201402L || _MSC_VER >= 1900
TEST_CASE_METHOD(TApp, "CallbackFlagsAuto", "[app]") {

    std::int64_t value{0};

    auto func = [&value](std::int64_t x) { value = x; };

    app.add_flag("-v", func);

    run();
    CHECK(0u == value);

    args = {"-v"};
    run();
    CHECK(1u == value);

    args = {"-vv"};
    run();
    CHECK(2u == value);

    CHECK_THROWS_AS(app.add_flag("hi", func), CLI::IncorrectConstruction);
}
#endif

TEST_CASE_METHOD(TApp, "Positionals", "[app]") {

    std::string posit1;
    std::string posit2;
    app.add_option("posit1", posit1);
    app.add_option("posit2", posit2);

    args = {"thing1", "thing2"};

    run();

    CHECK(app.count("posit1") == 1u);
    CHECK(app.count("posit2") == 1u);
    CHECK(posit1 == "thing1");
    CHECK(posit2 == "thing2");
}

TEST_CASE_METHOD(TApp, "ForcedPositional", "[app]") {
    std::vector<std::string> posit;
    auto *one = app.add_flag("--one");
    app.add_option("posit", posit);

    args = {"--one", "two", "three"};
    run();
    std::vector<std::string> answers1 = {"two", "three"};
    CHECK(one->count());
    CHECK(posit == answers1);

    args = {"--", "--one", "two", "three"};
    std::vector<std::string> answers2 = {"--one", "two", "three"};
    run();

    CHECK(!one->count());
    CHECK(posit == answers2);
}

TEST_CASE_METHOD(TApp, "MixedPositionals", "[app]") {

    int positional_int{0};
    std::string positional_string;
    app.add_option("posit1,--posit1", positional_int, "");
    app.add_option("posit2,--posit2", positional_string, "");

    args = {"--posit2", "thing2", "7"};

    run();

    CHECK(app.count("posit2") == 1u);
    CHECK(app.count("--posit1") == 1u);
    CHECK(positional_int == 7);
    CHECK(positional_string == "thing2");
}

TEST_CASE_METHOD(TApp, "BigPositional", "[app]") {
    std::vector<std::string> vec;
    app.add_option("pos", vec);

    args = {"one"};

    run();
    CHECK(vec == args);

    args = {"one", "two"};
    run();

    CHECK(vec == args);
}

#if (defined(CLI11_ENABLE_EXTRA_VALIDATORS) && CLI11_ENABLE_EXTRA_VALIDATORS == 1) ||                                  \
    (!defined(CLI11_DISABLE_EXTRA_VALIDATORS) || CLI11_DISABLE_EXTRA_VALIDATORS == 0)
TEST_CASE_METHOD(TApp, "VectorArgAndPositional", "[app]") {
    std::vector<std::string> vec;
    std::vector<int> ivec;
    app.add_option("pos", vec);
    app.add_option("--args", ivec)->check(CLI::Number);
    app.validate_optional_arguments();
    args = {"one"};

    run();
    CHECK(vec == args);

    args = {"--args", "1", "2"};

    run();
    CHECK(ivec.size() == 2);
    vec.clear();
    ivec.clear();

    args = {"--args", "1", "2", "one", "two"};
    run();

    CHECK(vec.size() == 2);
    CHECK(ivec.size() == 2);

    app.validate_optional_arguments(false);
    CHECK_THROWS(run());
}
#endif

TEST_CASE_METHOD(TApp, "Reset", "[app]") {

    app.add_flag("--simple");
    double doub{0.0};
    app.add_option("-d,--double", doub);

    args = {"--simple", "--double", "1.2"};

    run();

    CHECK(app.count("--simple") == 1u);
    CHECK(app.count("-d") == 1u);
    CHECK(doub == Approx(1.2));

    app.clear();

    CHECK(app.count("--simple") == 0u);
    CHECK(app.count("-d") == 0u);

    run();

    CHECK(app.count("--simple") == 1u);
    CHECK(app.count("-d") == 1u);
    CHECK(doub == Approx(1.2));
}

TEST_CASE_METHOD(TApp, "RemoveOption", "[app]") {
    app.add_flag("--one");
    auto *opt = app.add_flag("--two");

    CHECK(app.remove_option(opt));
    CHECK(!app.remove_option(opt));

    args = {"--two"};

    CHECK_THROWS_AS(run(), CLI::ExtrasError);
}

TEST_CASE_METHOD(TApp, "RemoveNeedsLinks", "[app]") {
    auto *one = app.add_flag("--one");
    auto *two = app.add_flag("--two");

    two->needs(one);
    one->needs(two);

    CHECK(app.remove_option(one));

    args = {"--two"};

    run();
}

TEST_CASE_METHOD(TApp, "RemoveExcludesLinks", "[app]") {
    auto *one = app.add_flag("--one");
    auto *two = app.add_flag("--two");

    two->excludes(one);
    one->excludes(two);

    CHECK(app.remove_option(one));

    args = {"--two"};

    run();  // Mostly hoping it does not crash
}

TEST_CASE_METHOD(TApp, "FileNotExists", "[app]") {
    std::string myfile{"TestNonFileNotUsed.txt"};
    REQUIRE_NOTHROW(CLI::NonexistentPath(myfile));

    std::string filename;
    auto *opt = app.add_option("--file", filename)->check(CLI::NonexistentPath, "path_check");
    args = {"--file", myfile};

    run();
    CHECK(filename == myfile);

    bool ok = static_cast<bool>(std::ofstream(myfile.c_str()).put('a'));  // create file
    CHECK(ok);
    CHECK_THROWS_AS(run(), CLI::ValidationError);
    // deactivate the check, so it should run now
    opt->get_validator("path_check")->active(false);
    CHECK_NOTHROW(run());
    std::remove(myfile.c_str());
    CHECK(!CLI::ExistingFile(myfile).empty());
}

#if defined CLI11_HAS_FILESYSTEM && CLI11_HAS_FILESYSTEM > 0 && defined(_MSC_VER)
TEST_CASE_METHOD(TApp, "filesystemWideName", "[app]") {
    std::filesystem::path myfile{L"voil\u20ac.txt"};

    std::filesystem::path fpath;
    app.add_option("--file", fpath)->check(CLI::ExistingFile, "existing file");

    CHECK_THROWS_AS(app.parse(L"--file voil\u20ac.txt"), CLI::ValidationError);

    bool ok = static_cast<bool>(std::ofstream(myfile).put('a'));  // create file
    CHECK(ok);

    // deactivate the check, so it should run now

    CHECK_NOTHROW(app.parse(L"--file voil\u20ac.txt"));

    CHECK(fpath == myfile);

    CHECK(std::filesystem::exists(fpath));
    std::filesystem::remove(myfile);
    CHECK(!std::filesystem::exists(fpath));
}
#endif

TEST_CASE_METHOD(TApp, "NotFileExists", "[app]") {
    std::string myfile{"TestNonFileNotUsed.txt"};
    CHECK(!CLI::ExistingFile(myfile).empty());

    std::string filename = "Failed";
    app.add_option("--file", filename)->check(!CLI::ExistingFile);
    args = {"--file", myfile};

    CHECK_NOTHROW(run());

    bool ok = static_cast<bool>(std::ofstream(myfile.c_str()).put('a'));  // create file
    CHECK(ok);
    CHECK_THROWS_AS(run(), CLI::ValidationError);

    std::remove(myfile.c_str());
    CHECK(!CLI::ExistingFile(myfile).empty());
}

TEST_CASE_METHOD(TApp, "FileExists", "[app]") {
    std::string myfile{"TestNonFileNotUsed.txt"};
    CHECK(!CLI::ExistingFile(myfile).empty());

    std::string filename = "Failed";
    app.add_option("--file", filename)->check(CLI::ExistingFile);
    args = {"--file", myfile};

    CHECK_THROWS_AS(run(), CLI::ValidationError);

    bool ok = static_cast<bool>(std::ofstream(myfile.c_str()).put('a'));  // create file
    CHECK(ok);
    run();
    CHECK(filename == myfile);

    std::remove(myfile.c_str());
    CHECK(!CLI::ExistingFile(myfile).empty());
}

TEST_CASE_METHOD(TApp, "ExistingFileEmptyDefaultValue", "[app]") {
    std::string filename = "";

    app.add_option("--file", filename)->check(CLI::ExistingFile);

    args = {};  // <-- key case: option not provided

    CHECK_NOTHROW(run());
    CHECK(filename.empty());
}

TEST_CASE_METHOD(TApp, "ExistingFileEmptyStringIsRejected", "[app]") {
    std::string filename = "initial_value";

    app.add_option("--file", filename)->check(CLI::ExistingFile);

    args = {"--file", ""};  // explicit empty string input

    CHECK_THROWS_AS(run(), CLI::ValidationError);
    CHECK(filename == "initial_value");  // ensure no overwrite
}

// Test for file name using std::filesystem::path
#if defined CLI11_HAS_FILESYSTEM && CLI11_HAS_FILESYSTEM > 0
TEST_CASE_METHOD(TApp, "ExistingFileEmptyFilesystemPathIsRejected", "[app]") {
    std::filesystem::path filename{"initial_value"};

    app.add_option("--file", filename)->check(CLI::ExistingFile);

    args = {"--file", ""};

    CHECK_THROWS_AS(run(), CLI::ValidationError);

    CHECK(filename == std::filesystem::path{"initial_value"});
}
#endif

TEST_CASE_METHOD(TApp, "DefaultedResult", "[app]") {
    std::string sval = "NA";
    int ival{0};
    auto *opts = app.add_option("--string", sval)->capture_default_str();
    auto *optv = app.add_option("--val", ival);
    args = {};
    run();
    CHECK("NA" == sval);
    std::string nString;
    opts->results(nString);
    CHECK("NA" == nString);
    int newIval = 0;
    // CHECK_THROWS_AS (optv->results(newIval), CLI::ConversionError);
    optv->default_str("442");
    optv->results(newIval);
    CHECK(442 == newIval);
}

TEST_CASE_METHOD(TApp, "OriginalOrder", "[app]") {
    std::vector<int> st1;
    CLI::Option *op1 = app.add_option("-a", st1);
    std::vector<int> st2;
    CLI::Option *op2 = app.add_option("-b", st2);

    args = {"-a", "1", "-b", "2", "-a3", "-a", "4"};

    run();

    CHECK(std::vector<int>({1, 3, 4}) == st1);
    CHECK(std::vector<int>({2}) == st2);

    CHECK(std::vector<CLI::Option *>({op1, op2, op1, op1}) == app.parse_order());
    app.clear();
    CHECK(app.parse_order().empty());
}

TEST_CASE_METHOD(TApp, "NeedsFlags", "[app]") {
    CLI::Option *opt = app.add_flag("-s,--string");
    app.add_flag("--both")->needs(opt);

    run();

    args = {"-s"};
    run();

    args = {"-s", "--both"};
    run();

    args = {"--both"};
    CHECK_THROWS_AS(run(), CLI::RequiresError);

    CHECK_NOTHROW(opt->needs(opt));
}

TEST_CASE_METHOD(TApp, "needsOptionFunction", "[app]") {
    std::string s1{"A"};
    std::string s2{"B"};
    app.add_flag("-s,--string");
    app.add_option_function<std::string>("file", [&](std::string const &str) { s1 = str; }, "input file");
    app.add_option_function<std::string>(
           "--something", [&](std::string const &str) { s2 = str; }, "something")
        ->needs("file");
    args = {"--something", "C"};
    CHECK_THROWS_AS(run(), CLI::RequiresError);
    CHECK(s2 == "B");
}

TEST_CASE_METHOD(TApp, "ExcludesFlags", "[app]") {
    CLI::Option *opt = app.add_flag("-s,--string");
    app.add_flag("--nostr")->excludes(opt);

    run();

    args = {"-s"};
    run();

    args = {"--nostr"};
    run();

    args = {"--nostr", "-s"};
    CHECK_THROWS_AS(run(), CLI::ExcludesError);

    args = {"--string", "--nostr"};
    CHECK_THROWS_AS(run(), CLI::ExcludesError);

    CHECK_THROWS_AS(opt->excludes(opt), CLI::IncorrectConstruction);
}

TEST_CASE_METHOD(TApp, "RemoveExcludesFlags", "[app]") {
    CLI::Option *opt = app.add_flag("-s,--string");
    CLI::Option *nostr = app.add_flag("--nostr")->excludes(opt);

    args = {"--nostr", "-s"};
    CHECK_THROWS_AS(run(), CLI::ExcludesError);

    args = {"-s", "--nostr"};
    CHECK_THROWS_AS(run(), CLI::ExcludesError);

    CHECK(app.help().find("Excludes:") != std::string::npos);

    CHECK(nostr->remove_excludes(opt));
    CHECK_FALSE(nostr->remove_excludes(opt));

    args = {"--nostr", "-s"};
    CHECK_NOTHROW(run());

    args = {"-s", "--nostr"};
    CHECK_NOTHROW(run());

    CHECK(app.help().find("Excludes:") == std::string::npos);
    CHECK_FALSE(opt->remove_excludes(nostr));

    // Also verify removing from the opposite option works symmetrically.
    nostr->excludes(opt);
    args = {"--nostr", "-s"};
    CHECK_THROWS_AS(run(), CLI::ExcludesError);

    CHECK(opt->remove_excludes(nostr));
    CHECK_NOTHROW(run());
    CHECK_FALSE(nostr->remove_excludes(opt));
}

TEST_CASE_METHOD(TApp, "ExcludesMixedFlags", "[app]") {
    CLI::Option *opt1 = app.add_flag("--opt1");
    app.add_flag("--opt2");
    CLI::Option *opt3 = app.add_flag("--opt3");
    app.add_flag("--no")->excludes(opt1, "--opt2", opt3);

    run();

    args = {"--no"};
    run();

    args = {"--opt2"};
    run();

    args = {"--no", "--opt1"};
    CHECK_THROWS_AS(run(), CLI::ExcludesError);

    args = {"--no", "--opt2"};
    CHECK_THROWS_AS(run(), CLI::ExcludesError);
}

TEST_CASE_METHOD(TApp, "NeedsMultiFlags", "[app]") {
    CLI::Option *opt1 = app.add_flag("--opt1");
    CLI::Option *opt2 = app.add_flag("--opt2");
    CLI::Option *opt3 = app.add_flag("--opt3");
    app.add_flag("--optall")->needs(opt1, opt2, opt3);  // NOLINT(readability-suspicious-call-argument)

    run();

    args = {"--opt1"};
    run();

    args = {"--opt2"};
    run();

    args = {"--optall"};
    CHECK_THROWS_AS(run(), CLI::RequiresError);

    args = {"--optall", "--opt1"};
    CHECK_THROWS_AS(run(), CLI::RequiresError);

    args = {"--optall", "--opt2", "--opt1"};
    CHECK_THROWS_AS(run(), CLI::RequiresError);

    args = {"--optall", "--opt1", "--opt2", "--opt3"};
    run();
}

TEST_CASE_METHOD(TApp, "NeedsMixedFlags", "[app]") {
    CLI::Option *opt1 = app.add_flag("--opt1");
    app.add_flag("--opt2");
    app.add_flag("--opt3");
    app.add_flag("--optall")->needs(opt1, "--opt2", "--opt3");

    run();

    args = {"--opt1"};
    run();

    args = {"--opt2"};
    run();

    args = {"--optall"};
    CHECK_THROWS_AS(run(), CLI::RequiresError);

    args = {"--optall", "--opt1"};
    CHECK_THROWS_AS(run(), CLI::RequiresError);

    args = {"--optall", "--opt2", "--opt1"};
    CHECK_THROWS_AS(run(), CLI::RequiresError);

    args = {"--optall", "--opt1", "--opt2", "--opt3"};
    run();
}

TEST_CASE_METHOD(TApp, "NeedsChainedFlags", "[app]") {
    CLI::Option *opt1 = app.add_flag("--opt1");
    CLI::Option *opt2 = app.add_flag("--opt2")->needs(opt1);
    app.add_flag("--opt3")->needs(opt2);

    run();

    args = {"--opt1"};
    run();

    args = {"--opt2"};
    CHECK_THROWS_AS(run(), CLI::RequiresError);

    args = {"--opt3"};
    CHECK_THROWS_AS(run(), CLI::RequiresError);

    args = {"--opt3", "--opt2"};
    CHECK_THROWS_AS(run(), CLI::RequiresError);

    args = {"--opt3", "--opt1"};
    CHECK_THROWS_AS(run(), CLI::RequiresError);

    args = {"--opt2", "--opt1"};
    run();

    args = {"--opt1", "--opt2", "--opt3"};
    run();
}

TEST_CASE_METHOD(TApp, "Env", "[app]") {

    put_env("CLI11_TEST_ENV_TMP", "2");

    int val{1};
    CLI::Option *vopt = app.add_option("--tmp", val)->envname("CLI11_TEST_ENV_TMP");

    run();

    CHECK(val == 2);
    CHECK(vopt->count() == 1u);

    vopt->required();
    run();

    unset_env("CLI11_TEST_ENV_TMP");
    CHECK_THROWS_AS(run(), CLI::RequiredError);
}

// curiously check if an environmental only option works
TEST_CASE_METHOD(TApp, "EnvOnly", "[app]") {

    put_env("CLI11_TEST_ENV_TMP", "2");

    int val{1};
    CLI::Option *vopt = app.add_option("", val)->envname("CLI11_TEST_ENV_TMP");

    run();

    CHECK(val == 2);
    CHECK(vopt->count() == 1u);

    vopt->required();
    run();

    unset_env("CLI11_TEST_ENV_TMP");
    CHECK_THROWS_AS(run(), CLI::RequiredError);
}

// reported bug #1013 on github
TEST_CASE_METHOD(TApp, "groupEnvRequired", "[app]") {
    std::string str;
    auto *group1 = app.add_option_group("group1");
    put_env("CLI11_TEST_GROUP_REQUIRED", "string_abc");
    group1->add_option("-f", str, "f")->envname("CLI11_TEST_GROUP_REQUIRED")->required();

    run();
    CHECK(str == "string_abc");
    unset_env("CLI11_TEST_GROUP_REQUIRED");
}

TEST_CASE_METHOD(TApp, "RangeInt", "[app]") {
    int x{0};
    app.add_option("--one", x)->check(CLI::Range(3, 6));

    args = {"--one=1"};
    CHECK_THROWS_AS(run(), CLI::ValidationError);

    args = {"--one=7"};
    CHECK_THROWS_AS(run(), CLI::ValidationError);

    args = {"--one=3"};
    run();

    args = {"--one=5"};
    run();

    args = {"--one=6"};
    run();
}

TEST_CASE_METHOD(TApp, "RangeDouble", "[app]") {

    double x{0.0};
    /// Note that this must be a double in Range, too
    app.add_option("--one", x)->check(CLI::Range(3.0, 6.0));

    args = {"--one=1"};
    CHECK_THROWS_AS(run(), CLI::ValidationError);

    args = {"--one=7"};
    CHECK_THROWS_AS(run(), CLI::ValidationError);

    args = {"--one=3"};
    run();

    args = {"--one=5"};
    run();

    args = {"--one=6"};
    run();
}

TEST_CASE_METHOD(TApp, "RangeFloat", "[app]") {

    float x{0.0f};
    /// Note that this must be a float in Range, too
    app.add_option("--one", x, "testing floats")->check(CLI::Range(3.0, 6.0));

    args = {"--one=1"};
    CHECK_THROWS_AS(run(), CLI::ValidationError);

    args = {"--one=7"};
    CHECK_THROWS_AS(run(), CLI::ValidationError);

    args = {"--one=3"};
    run();

    args = {"--one=5"};
    run();

    args = {"--one=6"};
    run();
}

TEST_CASE_METHOD(TApp, "RangeRejectsNaN", "[app]") {
    double value{0.0};
    app.add_option("--ratio", value)->check(CLI::Range(0.0, 1.0));
    args = {"--ratio", "nan"};
    CHECK_THROWS_AS(run(), CLI::ValidationError);
    args = {"--ratio", "NaN"};
    CHECK_THROWS_AS(run(), CLI::ValidationError);
    args = {"--ratio", "0"};
    CHECK_NOTHROW(run());
    CHECK(value == 0.0);
    args = {"--ratio", "1"};
    CHECK_NOTHROW(run());
    CHECK(value == 1.0);
}

TEST_CASE("RangeRejectsNaNEndpoints", "[app]") {
    const double nan = std::numeric_limits<double>::quiet_NaN();
    CHECK_THROWS_AS(CLI::Range(nan, 1.0), CLI::ValidationError);
    CHECK_THROWS_AS(CLI::Range(0.0, nan), CLI::ValidationError);
    CHECK_THROWS_AS(CLI::Range(nan), CLI::ValidationError);
}

TEST_CASE_METHOD(TApp, "PositiveNumberRejectsNaN", "[app]") {
    double value{0.0};
    app.add_option("--value", value)->check(CLI::PositiveNumber);
    args = {"--value", "nan"};
    CHECK_THROWS_AS(run(), CLI::ValidationError);
}

TEST_CASE_METHOD(TApp, "RangeWithInfiniteBounds", "[app]") {
    double value{0.0};
    const auto infinity = std::numeric_limits<double>::infinity();
    app.add_option("--value", value)->check(CLI::Range(-infinity, infinity));
    args = {"--value", "inf"};
    CHECK_NOTHROW(run());
    CHECK(value == infinity);
    args = {"--value", "-inf"};
    CHECK_NOTHROW(run());
    CHECK(value == -infinity);
    args = {"--value", "nan"};
    CHECK_THROWS_AS(run(), CLI::ValidationError);
}

TEST_CASE_METHOD(TApp, "NonNegative", "[app]") {

    std::string res;
    /// Note that this must be a double in Range, too
    app.add_option("--one", res)->check(CLI::NonNegativeNumber);

    args = {"--one=crazy"};
    try {
        // this should throw
        run();
        CHECK(false);
    } catch(const CLI::ValidationError &e) {
        std::string emess = e.what();
        CHECK(emess.size() < 70U);
    }
}

TEST_CASE_METHOD(TApp, "NeedsTrue", "[app]") {
    std::string str;
    app.add_option("-s,--string", str);
    app.add_flag("--opt1")->check([&](const std::string &) {
        return (str != "val_with_opt1") ? std::string("--opt1 requires --string val_with_opt1") : std::string{};
    });

    run();

    args = {"--opt1"};
    CHECK_THROWS_AS(run(), CLI::ValidationError);

    args = {"--string", "val"};
    run();

    args = {"--string", "val", "--opt1"};
    CHECK_THROWS_AS(run(), CLI::ValidationError);

    args = {"--string", "val_with_opt1", "--opt1"};
    run();

    args = {"--opt1", "--string", "val_with_opt1"};  // order is not relevant
    run();
}

// Check to make sure programmatic access to left over is available
TEST_CASE_METHOD(TApp, "AllowExtras", "[app]") {

    app.allow_extras();

    bool val{true};
    app.add_flag("-f", val);

    args = {"-x", "-f"};

    REQUIRE_NOTHROW(run());
    CHECK(val);
    CHECK(std::vector<std::string>({"-x"}) == app.remaining());

    app.allow_extras(CLI::ExtrasMode::Ignore);
    val = false;
    REQUIRE_NOTHROW(run());
    CHECK(val);
    CHECK(app.remaining().empty());
}

TEST_CASE_METHOD(TApp, "AllowExtrasOrder", "[app]") {

    app.allow_extras();

    args = {"-x", "-f"};
    REQUIRE_NOTHROW(run());
    CHECK(std::vector<std::string>({"-x", "-f"}) == app.remaining());

    std::vector<std::string> left_over = app.remaining();
    app.parse(left_over);
    CHECK(std::vector<std::string>({"-f", "-x"}) == app.remaining());
    CHECK(left_over == app.remaining_for_passthrough());
}

TEST_CASE_METHOD(TApp, "AllowExtrasCascade", "[app]") {

    app.allow_extras();
    args = {"-x", "45", "-f", "27"};
    REQUIRE_NOTHROW(run());
    CHECK(std::vector<std::string>({"-x", "45", "-f", "27"}) == app.remaining());

    std::vector<std::string> left_over = app.remaining_for_passthrough();

    CLI::App capp{"cascade_program"};
    int v1 = 0;
    int v2 = 0;
    capp.add_option("-x", v1);
    capp.add_option("-f", v2);

    capp.parse(left_over);
    CHECK(45 == v1);
    CHECK(27 == v2);
}

TEST_CASE_METHOD(TApp, "AllowExtrasAssumptions", "[app]") {

    app.allow_extras(CLI::ExtrasMode::AssumeSingleArgument);

    std::string one;
    std::string two;
    app.add_option("--one", one);
    app.add_option("two", two);
    args = {"--one", "45", "--three", "27", "this"};

    REQUIRE_NOTHROW(run());
    CHECK(one == "45");
    CHECK(two == "this");
    CHECK(app.remaining().size() == 2U);

    two.clear();
    app.allow_extras(CLI::ExtrasMode::AssumeMultipleArguments);

    run();
    CHECK(one == "45");
    CHECK(two.empty());
    CHECK(app.remaining().size() == 3U);
    app.allow_extras(CLI::ExtrasMode::AssumeSingleArgument);
    CHECK(app.get_allow_extras_mode() == CLI::ExtrasMode::AssumeSingleArgument);
    args = {"--three", "27", "--one", "45", "this"};
    run();
    CHECK(one == "45");
    CHECK(two == "this");
    CHECK(app.remaining().size() == 2U);

    app.allow_extras(CLI::ExtrasMode::AssumeMultipleArguments);
    CHECK(app.get_allow_extras_mode() == CLI::ExtrasMode::AssumeMultipleArguments);
    args = {"--three", "27", "extra", "--one", "45", "this"};
    one.clear();
    two.clear();
    run();
    CHECK(one == "45");
    CHECK(two == "this");
    CHECK(app.remaining().size() == 3U);
}

TEST_CASE_METHOD(TApp, "AllowExtrasImmediateError", "[app]") {

    int v1{0};
    int v2{0};
    app.add_option("-f", v1)->trigger_on_parse();
    app.add_option("-x", v2);
    args = {"-x", "15", "-f", "17", "-g", "19"};
    CHECK_THROWS_AS(run(), CLI::ExtrasError);
    CHECK(v1 == 17);
    CHECK(app.remaining().size() == 2U);
    args = {"-x", "21", "-f", "23", "-g", "25"};
    app.allow_extras(CLI::ExtrasMode::ErrorImmediately);
    CHECK_THROWS_AS(run(), CLI::ExtrasError);
    CHECK(v1 == 23);  // -f still triggers
    CHECK(v2 == 15);
    CHECK(app.remaining().empty());
    args = {"-x", "27", "-g", "29", "-f", "31"};
    CHECK_THROWS_AS(run(), CLI::ExtrasError);
    CHECK(v1 == 23);  // -f did not trigger
    CHECK(v2 == 15);
    CHECK(app.remaining().empty());
}

TEST_CASE_METHOD(TApp, "PrefixCommand", "[app]") {
    int v1{0};
    int v2{0};
    app.add_option("-f", v1);
    app.add_option("-x", v2);
    app.prefix_command();
    args = {"-x", "45", "-f", "27"};
    run();
    auto rem = app.remaining();
    CHECK(rem.empty());

    args = {"-x", "45", "-f", "27", "--test", "23"};

    run();
    rem = app.remaining();
    CHECK(rem.size() == 2U);

    args = {"-x", "45", "-f", "27", "--", "--test", "23"};

    run();
    rem = app.remaining();
    CHECK(rem.size() == 3U);

    args = {"-x", "45", "--test4", "-f", "27", "--test", "23"};

    run();
    rem = app.remaining();
    CHECK(rem.size() == 5U);

    app.prefix_command(CLI::PrefixCommandMode::SeparatorOnly);
    CHECK_THROWS_AS(run(), CLI::ExtrasError);

    args = {"-x", "45", "positional", "-f", "27", "--test", "23"};
    CHECK_THROWS_AS(run(), CLI::ExtrasError);

    args = {"-x", "45", "-f", "27", "--", "--test", "23"};

    run();
    rem = app.remaining();
    CHECK(rem.size() == 3U);

    args = {"-x", "45", "--test4", "-f", "27", "--", "--test", "23"};

    CHECK_THROWS_AS(run(), CLI::ExtrasError);
    app.allow_extras(true);
    run();
    rem = app.remaining();
    CHECK(rem.size() == 4U);
}

// PrefixCommandMode::PositionalOnly must not stop parsing at an unrecognized *option*; a
// registered option after one still gets recognized regardless of order (#1374)
TEST_CASE_METHOD(TApp, "PrefixCommandPositionalOnly", "[app]") {
    bool known{false};
    app.add_flag("--known", known);
    app.prefix_command(CLI::PrefixCommandMode::PositionalOnly);

    args = {"--known", "--unknown"};
    run();
    CHECK(known);
    CHECK(app.remaining().size() == 1U);

    known = false;
    args = {"--unknown", "--known"};
    run();
    CHECK(known);
    CHECK(app.remaining().size() == 1U);  // only "--unknown" left over

    // a positional still stops parsing and dumps everything after it
    known = false;
    args = {"positional", "--known"};
    run();
    CHECK_FALSE(known);
    CHECK(app.remaining() == std::vector<std::string>{"positional", "--known"});

    // the "--" separator also stops parsing
    known = false;
    args = {"--", "--known"};
    run();
    CHECK_FALSE(known);
    CHECK(app.remaining() == std::vector<std::string>{"--", "--known"});
}

// makes sure the error throws on the rValue version of the parse
TEST_CASE_METHOD(TApp, "ExtrasErrorRvalueParse", "[app]") {

    CHECK_THROWS_AS(app.parse(std::vector<std::string>({"-x", "45", "-f", "27"})), CLI::ExtrasError);
}

// the two-argument ExtrasError(name, args) must still report its class name through get_name(),
// like every other error class, while preserving the message content
TEST_CASE_METHOD(TApp, "ExtrasErrorName", "[app]") {
    app.name("myprog");
    args = {"extra1", "extra2"};
    try {
        run();
        CHECK(false);
    } catch(const CLI::ExtrasError &err) {
        CHECK(err.get_name() == "ExtrasError");
        std::string message = err.what();
        CHECK_THAT(message, Contains("extra1"));
        CHECK_THAT(message, Contains("extra2"));
        CHECK_THAT(message, Contains("myprog"));
    }
}

TEST_CASE_METHOD(TApp, "AllowExtrasCascadeDirect", "[app]") {

    app.allow_extras();

    args = {"-x", "45", "-f", "27"};
    REQUIRE_NOTHROW(run());
    CHECK(std::vector<std::string>({"-x", "45", "-f", "27"}) == app.remaining());

    CLI::App capp{"cascade_program"};
    int v1{0};
    int v2{0};
    capp.add_option("-x", v1);
    capp.add_option("-f", v2);

    capp.parse(app.remaining_for_passthrough());
    CHECK(45 == v1);
    CHECK(27 == v2);
}

TEST_CASE_METHOD(TApp, "AllowExtrasArgModify", "[app]") {

    int v1{0};
    int v2{0};
    app.allow_extras();
    app.add_option("-f", v2);
    args = {"27", "-f", "45", "-x"};
    app.parse(args);
    CHECK(std::vector<std::string>({"45", "-x"}) == args);

    CLI::App capp{"cascade_program"};

    capp.add_option("-x", v1);

    capp.parse(args);
    CHECK(45 == v1);
    CHECK(27 == v2);
}

// Test horrible error
TEST_CASE_METHOD(TApp, "CheckShortFail", "[app]") {
    args = {"--two"};

    CHECK_THROWS_AS(CLI::detail::AppFriend::parse_arg(&app, args, CLI::detail::Classifier::SHORT, false),
                    CLI::HorribleError);
}

// Test horrible error
TEST_CASE_METHOD(TApp, "CheckLongFail", "[app]") {
    args = {"-t"};

    CHECK_THROWS_AS(CLI::detail::AppFriend::parse_arg(&app, args, CLI::detail::Classifier::LONG, false),
                    CLI::HorribleError);
}

// Test horrible error
TEST_CASE_METHOD(TApp, "CheckWindowsFail", "[app]") {
    args = {"-t"};

    CHECK_THROWS_AS(CLI::detail::AppFriend::parse_arg(&app, args, CLI::detail::Classifier::WINDOWS_STYLE, false),
                    CLI::HorribleError);
}

// Test horrible error
TEST_CASE_METHOD(TApp, "CheckOtherFail", "[app]") {
    args = {"-t"};

    CHECK_THROWS_AS(CLI::detail::AppFriend::parse_arg(&app, args, CLI::detail::Classifier::NONE, false),
                    CLI::HorribleError);
}

// Test horrible error
TEST_CASE_METHOD(TApp, "CheckSubcomFail", "[app]") {
    args = {"subcom"};

    CHECK_THROWS_AS(CLI::detail::AppFriend::parse_subcommand(&app, args), CLI::HorribleError);
}

TEST_CASE_METHOD(TApp, "FallthroughParents", "[app]") {
    auto *sub = app.add_subcommand("test");
    CHECK(&app == CLI::detail::AppFriend::get_fallthrough_parent(sub));

    auto *ssub = sub->add_subcommand("sub2");
    CHECK(sub == CLI::detail::AppFriend::get_fallthrough_parent(ssub));

    auto *og1 = app.add_option_group("g1");
    auto *og2 = og1->add_option_group("g2");
    auto *og3 = og2->add_option_group("g3");
    CHECK(&app == CLI::detail::AppFriend::get_fallthrough_parent(og3));

    auto *ogb1 = sub->add_option_group("g1");
    auto *ogb2 = ogb1->add_option_group("g2");
    auto *ogb3 = ogb2->add_option_group("g3");
    CHECK(sub == CLI::detail::AppFriend::get_fallthrough_parent(ogb3));

    ogb2->name("groupb");
    CHECK(ogb2 == CLI::detail::AppFriend::get_fallthrough_parent(ogb3));

    CHECK(CLI::detail::AppFriend::get_fallthrough_parent(&app) == nullptr);
}

TEST_CASE_METHOD(TApp, "ConstFallthroughParents", "[app]") {
    auto *sub = app.add_subcommand("test");
    CHECK(&app == CLI::detail::AppFriend::get_fallthrough_parent(const_cast<const CLI::App *>(sub)));

    auto *ssub = sub->add_subcommand("sub2");
    CHECK(sub == CLI::detail::AppFriend::get_fallthrough_parent(const_cast<const CLI::App *>(ssub)));

    auto *og1 = app.add_option_group("g1");
    auto *og2 = og1->add_option_group("g2");
    auto *og3 = og2->add_option_group("g3");
    CHECK(&app == CLI::detail::AppFriend::get_fallthrough_parent(const_cast<const CLI::Option_group *>(og3)));

    auto *ogb1 = sub->add_option_group("g1");
    auto *ogb2 = ogb1->add_option_group("g2");
    auto *ogb3 = ogb2->add_option_group("g3");
    CHECK(sub == CLI::detail::AppFriend::get_fallthrough_parent(const_cast<const CLI::Option_group *>(ogb3)));

    ogb2->name("groupb");
    CHECK(ogb2 == CLI::detail::AppFriend::get_fallthrough_parent(const_cast<const CLI::Option_group *>(ogb3)));

    CHECK(CLI::detail::AppFriend::get_fallthrough_parent(const_cast<const CLI::App *>(&app)) == nullptr);
}

TEST_CASE_METHOD(TApp, "OptionWithDefaults", "[app]") {
    int someint{2};
    app.add_option("-a", someint)->capture_default_str();

    args = {"-a1", "-a2"};

    CHECK_THROWS_AS(run(), CLI::ArgumentMismatch);
}

// Added to test ->transform
TEST_CASE_METHOD(TApp, "OrderedModifyingTransforms", "[app]") {
    std::vector<std::string> val;
    auto *m = app.add_option("-m", val);
    m->transform([](std::string x) { return x + "1"; });
    m->transform([](std::string x) { return x + "2"; });

    args = {"-mone", "-mtwo"};

    run();

    CHECK(std::vector<std::string>({"one21", "two21"}) == val);
}

// non standard options
TEST_CASE_METHOD(TApp, "nonStandardOptions", "[app]") {
    std::string string1;
    CHECK_THROWS_AS(app.add_option("-single", string1), CLI::BadNameString);
    app.allow_non_standard_option_names();
    CHECK(app.get_allow_non_standard_option_names());
    app.add_option("-single", string1);
    args = {"-single", "string1"};

    run();

    CHECK(string1 == "string1");
}

TEST_CASE_METHOD(TApp, "nonStandardOptions2", "[app]") {
    std::vector<std::string> strings;
    app.allow_non_standard_option_names();
    app.add_option("-single,--single,-m", strings);
    args = {"-single", "string1", "--single", "string2"};

    run();

    CHECK(strings == std::vector<std::string>{"string1", "string2"});
}

TEST_CASE_METHOD(TApp, "nonStandardOptionsIntersect", "[app]") {
    std::vector<std::string> strings;
    app.allow_non_standard_option_names();
    app.add_option("-s,-t");
    CHECK_THROWS_AS(app.add_option("-single,--single", strings), CLI::OptionAlreadyAdded);
}

TEST_CASE_METHOD(TApp, "nonStandardOptionsIntersect2", "[app]") {
    std::vector<std::string> strings;
    app.allow_non_standard_option_names();
    app.add_option("-single,--single", strings);
    CHECK_THROWS_AS(app.add_option("-s,-t"), CLI::OptionAlreadyAdded);
}

TEST_CASE_METHOD(TApp, "ThrowingTransform", "[app]") {
    std::string val;
    auto *m = app.add_option("-m,--mess", val);
    m->transform([](std::string) -> std::string { throw CLI::ValidationError("My Message"); });

    REQUIRE_NOTHROW(run());

    args = {"-mone"};

    REQUIRE_THROWS_AS(run(), CLI::ValidationError);

    try {
        run();
    } catch(const CLI::ValidationError &e) {
        CHECK(std::string("--mess: My Message") == e.what());
    }
}

// This was added to make running a simple function on each item easier
TEST_CASE_METHOD(TApp, "EachItem", "[app]") {

    std::vector<std::string> results;
    std::vector<std::string> dummy;

    auto *opt = app.add_option("--vec", dummy);

    opt->each([&results](std::string item) { results.push_back(item); });

    args = {"--vec", "one", "two", "three"};

    run();

    CHECK(dummy == results);
}

// #128
TEST_CASE_METHOD(TApp, "RepeatingMultiArgumentOptions", "[app]") {
    std::vector<std::string> entries;
    app.add_option("--entry", entries, "set a key and value")->type_name("KEY VALUE")->type_size(-2);

    args = {"--entry", "key1", "value1", "--entry", "key2", "value2"};
    REQUIRE_NOTHROW(run());
    CHECK(std::vector<std::string>({"key1", "value1", "key2", "value2"}) == entries);

    args.pop_back();
    REQUIRE_THROWS_AS(run(), CLI::ArgumentMismatch);
}

// #122
TEST_CASE_METHOD(TApp, "EmptyOptionEach", "[app]") {
    std::string q;
    app.add_option("--each")->each([&q](std::string s) { q = s; });

    args = {"--each", "that"};
    run();

    CHECK("that" == q);
}

// #122
TEST_CASE_METHOD(TApp, "EmptyOptionFail", "[app]") {
    app.add_option("--each");

    args = {"--each", "that"};
    run();
}

TEST_CASE_METHOD(TApp, "BeforeRequirements", "[app]") {
    app.add_flag_function("-a", [](std::int64_t) { throw CLI::Success(); });
    app.add_flag_function("-b", [](std::int64_t) { throw CLI::CallForHelp(); });

    args = {"extra"};
    CHECK_THROWS_AS(run(), CLI::ExtrasError);

    args = {"-a", "extra"};
    CHECK_THROWS_AS(run(), CLI::Success);

    args = {"-b", "extra"};
    CHECK_THROWS_AS(run(), CLI::CallForHelp);

    // These run in definition order.
    args = {"-a", "-b", "extra"};
    CHECK_THROWS_AS(run(), CLI::Success);

    // Currently, the original order is not preserved when calling callbacks
    // args = {"-b", "-a", "extra"};
    // CHECK_THROWS_AS (run(), CLI::CallForHelp);
}

// #209
TEST_CASE_METHOD(TApp, "CustomUserSepParse", "[app]") {

    std::vector<int> vals{1, 2, 3};
    args = {"--idx", "1,2,3"};
    auto *opt = app.add_option("--idx", vals)->delimiter(',');
    run();
    CHECK(std::vector<int>({1, 2, 3}) == vals);
    std::vector<int> vals2;
    // check that the results vector gets the results in the same way
    opt->results(vals2);
    CHECK(vals == vals2);

    app.remove_option(opt);

    app.add_option("--idx", vals)->delimiter(',')->capture_default_str();
    run();
    CHECK(std::vector<int>({1, 2, 3}) == vals);
}

// #209
TEST_CASE_METHOD(TApp, "DefaultUserSepParse", "[app]") {

    std::vector<std::string> vals;
    args = {"--idx", "1 2 3", "4 5 6"};
    auto *opt = app.add_option("--idx", vals, "");
    run();
    CHECK(std::vector<std::string>({"1 2 3", "4 5 6"}) == vals);
    opt->delimiter(',');
    run();
    CHECK(std::vector<std::string>({"1 2 3", "4 5 6"}) == vals);
}

// #209
TEST_CASE_METHOD(TApp, "BadUserSepParse", "[app]") {

    std::vector<int> vals;
    app.add_option("--idx", vals);

    args = {"--idx", "1;2;3"};

    CHECK_THROWS_AS(run(), CLI::ConversionError);
}

// #209
TEST_CASE_METHOD(TApp, "CustomUserSepParse2", "[app]") {

    std::vector<int> vals{1, 2, 3};
    args = {"--idx", "1,2,"};
    auto *opt = app.add_option("--idx", vals)->delimiter(',');
    run();
    CHECK(std::vector<int>({1, 2}) == vals);

    app.remove_option(opt);

    app.add_option("--idx", vals, "")->delimiter(',')->capture_default_str();
    run();
    CHECK(std::vector<int>({1, 2}) == vals);
}

TEST_CASE_METHOD(TApp, "CustomUserSepParseFunction", "[app]") {

    std::vector<int> vals{1, 2, 3};
    args = {"--idx", "1,2,3"};
    app.add_option_function<std::vector<int>>("--idx", [&vals](std::vector<int> v) { vals = std::move(v); })
        ->delimiter(',');
    run();
    CHECK(std::vector<int>({1, 2, 3}) == vals);
}

// delimiter removal
TEST_CASE_METHOD(TApp, "CustomUserSepParseToggle", "[app]") {

    std::vector<std::string> vals;
    args = {"--idx", "1,2,3"};
    auto *opt = app.add_option("--idx", vals)->delimiter(',');
    run();
    CHECK(std::vector<std::string>({"1", "2", "3"}) == vals);
    opt->delimiter('\0');
    run();
    CHECK(std::vector<std::string>({"1,2,3"}) == vals);
    opt->delimiter(',');
    run();
    CHECK(std::vector<std::string>({"1", "2", "3"}) == vals);
}

// #209
TEST_CASE_METHOD(TApp, "CustomUserSepParse3", "[app]") {

    std::vector<int> vals = {1, 2, 3};
    args = {"--idx",
            "1",
            ","
            "2"};
    auto *opt = app.add_option("--idx", vals)->delimiter(',');
    run();
    CHECK(std::vector<int>({1, 2}) == vals);
    app.remove_option(opt);

    app.add_option("--idx", vals)->delimiter(',');
    run();
    CHECK(std::vector<int>({1, 2}) == vals);
}

// #209
TEST_CASE_METHOD(TApp, "CustomUserSepParse4", "[app]") {

    std::vector<int> vals;
    args = {"--idx", "1,    2"};
    auto *opt = app.add_option("--idx", vals)->delimiter(',')->capture_default_str();
    run();
    CHECK(std::vector<int>({1, 2}) == vals);

    app.remove_option(opt);

    app.add_option("--idx", vals)->delimiter(',');
    run();
    CHECK(std::vector<int>({1, 2}) == vals);
}

// #218
TEST_CASE_METHOD(TApp, "CustomUserSepParse5", "[app]") {

    std::vector<std::string> bar;
    args = {"this", "is", "a", "test"};
    auto *opt = app.add_option("bar", bar, "bar");
    run();
    CHECK(std::vector<std::string>({"this", "is", "a", "test"}) == bar);

    app.remove_option(opt);
    args = {"this", "is", "a", "test"};
    app.add_option("bar", bar, "bar")->capture_default_str();
    run();
    CHECK(std::vector<std::string>({"this", "is", "a", "test"}) == bar);
}

// #218
TEST_CASE_METHOD(TApp, "logFormSingleDash", "[app]") {
    bool verbose{false};
    bool veryverbose{false};
    bool veryveryverbose{false};
    app.name("testargs");
    app.allow_extras();
    args = {"-v", "-vv", "-vvv"};
    app.final_callback([&]() {
        auto rem = app.remaining();
        for(auto &arg : rem) {
            if(arg == "-v") {
                verbose = true;
            }
            if(arg == "-vv") {
                veryverbose = true;
            }
            if(arg == "-vvv") {
                veryveryverbose = true;
            }
        }
    });
    run();
    CHECK(app.remaining().size() == 3U);
    CHECK(verbose);
    CHECK(veryverbose);
    CHECK(veryveryverbose);
}

TEST_CASE("C20_compile", "simple") {
    CLI::App app{"test"};
    auto *flag = app.add_flag("--flag", "desc");

    app.parse("--flag");
    CHECK_FALSE(flag->empty());
}

#ifdef _WIN32
// The precompiled mode does not include any Windows headers through CLI11
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

static int spawn_subprocess_win32(const wchar_t *path, wchar_t *commandline) {
    STARTUPINFOW si{};
    si.cb = sizeof(si);
    PROCESS_INFORMATION pi{};
    REQUIRE(CreateProcessW(path, commandline, nullptr, nullptr, FALSE, 0, nullptr, nullptr, &si, &pi));
    WaitForSingleObject(pi.hProcess, INFINITE);

    DWORD exitcode;  // NOLINT(cppcoreguidelines-init-variables)
    REQUIRE(GetExitCodeProcess(pi.hProcess, &exitcode));

    return static_cast<int>(exitcode);
}
#else
#include <pthread.h>
static int spawn_subprocess_posix(const char *path, char *const *argv) {
    // NOLINTBEGIN(cppcoreguidelines-init-variables)
    pid_t pid;
    sigset_t old, reset;
    struct sigaction sa, oldint, oldquit;
    std::memset(&sa, 0, sizeof(sa));
    sa.sa_handler = SIG_IGN;
    int status = -1, ret;
    posix_spawnattr_t attr;
    // NOLINTEND(cppcoreguidelines-init-variables)

    pthread_testcancel();

    sigaction(SIGINT, &sa, &oldint);
    sigaction(SIGQUIT, &sa, &oldquit);
    sigaddset(&sa.sa_mask, SIGCHLD);
    sigprocmask(SIG_BLOCK, &sa.sa_mask, &old);

    sigemptyset(&reset);
    if(oldint.sa_handler != SIG_IGN)
        sigaddset(&reset, SIGINT);
    if(oldquit.sa_handler != SIG_IGN)
        sigaddset(&reset, SIGQUIT);
    posix_spawnattr_init(&attr);
    posix_spawnattr_setsigmask(&attr, &old);
    posix_spawnattr_setsigdefault(&attr, &reset);
    posix_spawnattr_setflags(&attr, POSIX_SPAWN_SETSIGDEF | POSIX_SPAWN_SETSIGMASK);
    CHECK((ret = posix_spawn(&pid, path, nullptr, &attr, argv, nullptr)) == 0);

    if(ret == 0)
        while(waitpid(pid, &status, 0) < 0 && errno != EINTR) {
        }

    sigaction(SIGINT, &oldint, nullptr);
    sigaction(SIGQUIT, &oldquit, nullptr);
    sigprocmask(SIG_SETMASK, &old, nullptr);

    return status;
}
#endif

static int spawn_app_exe(const tchar *path) {
#ifdef _WIN32
    std::wstring args{L"app_exe 1234 false \"hello world\""};
    return spawn_subprocess_win32(path, &args[0]);
#else
    std::string arg0{"app_exe"};
    std::string arg1{"1234"};
    std::string arg2{"false"};
    std::string arg3{"hello world"};
    // NOLINTNEXTLINE(modernize-avoid-c-arrays)
    char *const args[] = {&arg0[0], &arg1[0], &arg2[0], &arg3[0], nullptr};
    return spawn_subprocess_posix(path, args);
#endif
}

// #845
TEST_CASE("Ensure UTF-8", "[app]") {
    auto retval = spawn_app_exe(PLATFORM_TEXT(CLI11_ENSURE_UTF8_EXE));

    if(retval == -1) {
        FAIL("Executable " CLI11_ENSURE_UTF8_EXE " reported that argv pointer changed where it should not have been");
    }

    if(retval > 0) {
        FAIL("Executable " CLI11_ENSURE_UTF8_EXE " reported different argv at index " << (retval - 1));
    }

    if(retval != 0) {
        FAIL("Executable " CLI11_ENSURE_UTF8_EXE " failed with an unknown return code");
    }
}

// #845
TEST_CASE("Ensure UTF-8 called twice", "[app]") {
    auto retval = spawn_app_exe(PLATFORM_TEXT(CLI11_ENSURE_UTF8_TWICE_EXE));

    if(retval == -1) {
        FAIL("Executable " CLI11_ENSURE_UTF8_TWICE_EXE
             " reported that argv pointer changed where it should not have been");
    }

    if(retval > 0) {
        FAIL("Executable " CLI11_ENSURE_UTF8_TWICE_EXE " reported different argv at index " << (retval - 1));
    }

    if(retval != 0) {
        FAIL("Executable " CLI11_ENSURE_UTF8_TWICE_EXE " failed with an unknown return code");
    }
}

#ifndef CLI11_TEST_RTTI_OVERRIDDEN
#if defined(_CPPRTTI) || (!defined(_MSC_VER) && (defined(__cpp_rtti) || defined(__GXX_RTTI)))
TEST_CASE_METHOD(TApp, "CustomConfigRTTIDetection", "[app]") {
    struct OtherConfig : CLI::Config {
        std::string to_config(const CLI::App *, bool, bool, std::string) const override { return {}; }
        std::vector<CLI::ConfigItem> from_config(std::istream &) const override { return {}; }
    };

    // The static cast in get_config_formatter_base is undefined behavior for OtherConfig.
    REQUIRE(CLI11_USE_STATIC_RTTI == 0);
    app.config_formatter(std::make_shared<OtherConfig>());
    CHECK(app.get_config_formatter_base() == nullptr);
}
#else
TEST_CASE("StaticRTTIWithoutRTTI", "[app]") { CHECK(CLI11_USE_STATIC_RTTI == 1); }
#endif
#endif

TEST_CASE_METHOD(TApp, "defaultValCheckDeferredForAllCallbackModes", "[app]") {
    const bool run_default_callback = GENERATE(false, true);
    const bool trigger_on_parse = GENERATE(false, true);
    const bool check_first = GENERATE(false, true);
    INFO("run_default_callback := " << run_default_callback << ", trigger_on_parse := " << trigger_on_parse
                                    << ", check_first := " << check_first);

    int number{7};
    auto *opt = app.add_option("-n", number)
                    ->run_callback_for_default(run_default_callback)
                    ->trigger_on_parse(trigger_on_parse);
    if(check_first) {
        opt->check(CLI::PositiveNumber);
    }
    CHECK_NOTHROW(opt->default_val_deferred(0));
    if(!check_first) {
        opt->check(CLI::PositiveNumber);
    }
    CHECK(number == 7);
    CHECK(opt->count() == 0);
    CHECK_FALSE(opt->get_callback_run());

    CHECK_THROWS_AS(run(), CLI::ValidationError);
    CHECK(number == 7);
    CHECK(opt->count() == 0);

    args = {"-n", "3"};
    CHECK_NOTHROW(run());
    CHECK(number == 3);
    CHECK(opt->count() == 1);
    args.clear();
    number = 7;

    CHECK_NOTHROW(opt->default_val_deferred(2));
    CHECK_NOTHROW(run());
    CHECK(number == ((run_default_callback && !trigger_on_parse) ? 2 : 7));
    CHECK(opt->count() == 0);
    CHECK_FALSE(opt->get_callback_run());
}

TEST_CASE_METHOD(TApp, "defaultValValidationDuringParse", "[app]") {
    const bool bound = GENERATE(false, true);
    const bool force = GENERATE(false, true);
    INFO("bound := " << bound << ", force := " << force);
    int number{7};
    auto *opt = bound ? app.add_option("someNumber,-n,--someNumber", number)
                      : app.add_option("someNumber,-n,--someNumber", "Some number");
    opt->check(CLI::PositiveNumber)->force_callback(force);

    REQUIRE_NOTHROW(opt->default_val_deferred(0));
    CHECK(number == 7);
    CHECK(opt->empty());

    SECTION("Invalid default is rejected when used") {
        REQUIRE_THROWS_AS(run(), CLI::ValidationError);
        CHECK(number == 7);
        CHECK(opt->empty());
    }
    SECTION("Valid input overrides the invalid default") {
        args = {"--someNumber", "3"};
        REQUIRE_NOTHROW(run());
        CHECK(opt->count() == 1);
        CHECK(opt->as<int>() == 3);
        CHECK(number == (bound ? 3 : 7));
    }
    SECTION("Invalid input is still rejected") {
        args = {"-n", "0"};
        REQUIRE_THROWS_AS(run(), CLI::ValidationError);
        CHECK(number == 7);
    }
    SECTION("Valid default is processed without counting as input") {
        REQUIRE_NOTHROW(opt->default_val_deferred(2));
        CHECK(number == 7);
        REQUIRE_NOTHROW(run());
        CHECK(opt->empty());
        CHECK(opt->as<int>() == 2);
        CHECK(number == (bound ? 2 : 7));
    }
}

TEST_CASE_METHOD(TApp, "defaultValSkippedWhenOverridden", "[app]") {
    int number{7};
    auto *opt = app.add_option("-n", number)->check(CLI::PositiveNumber);
    CHECK_NOTHROW(opt->default_val_deferred(0));
    args = {"-n", "3"};
    CHECK_NOTHROW(run());
    CHECK(number == 3);
    CHECK(opt->count() == 1);

    opt->default_val_deferred("not an integer");
    CHECK_NOTHROW(run());
    CHECK(number == 3);
    CHECK(opt->count() == 1);

    args = {"-n", "0"};
    CHECK_THROWS_AS(run(), CLI::ValidationError);
}

TEST_CASE_METHOD(TApp, "defaultValConversionDeferredUntilUsed", "[app]") {
    const bool force = GENERATE(false, true);
    int number{7};
    auto *opt = app.add_option("-n", number)->force_callback(force);
    CHECK_NOTHROW(opt->default_val_deferred("not an integer"));
    args = {"-n", "3"};
    CHECK_NOTHROW(run());
    CHECK(number == 3);
    args.clear();
    CHECK_THROWS_AS(run(), CLI::ConversionError);
}

TEST_CASE_METHOD(TApp, "defaultValCheckDeferredInSubcommandsAndGroups", "[app]") {
    const bool subcommand = GENERATE(false, true);
    CLI::App *command = subcommand ? app.add_subcommand("command") : app.add_option_group("group");
    if(subcommand) {
        int unused{7};
        command->add_option("--unused", unused)->default_val_deferred(0)->check(CLI::PositiveNumber);
        CHECK_NOTHROW(run());
        CHECK(unused == 7);
        command->remove_option(command->get_option("--unused"));
        args = {"command"};
    }
    int number{7};
    CHECK_NOTHROW(command->add_option("-n", number)->default_val_deferred(0)->check(CLI::PositiveNumber));
    CHECK_THROWS_AS(run(), CLI::ValidationError);
    CHECK(number == 7);
}

TEST_CASE_METHOD(TApp, "defaultValInUnusedImmediateGroup", "[app]") {
    const bool force = GENERATE(false, true);
    int number{7};
    int calls{0};
    auto *group = app.add_option_group("group")->immediate_callback();
    group->callback([&calls]() { ++calls; });
    auto *opt =
        group->add_option("-n", number)->force_callback(force)->default_val_deferred(0)->check(CLI::PositiveNumber);
    CHECK_THROWS_AS(run(), CLI::ValidationError);
    CHECK(number == 7);
    opt->default_val_deferred(2);
    CHECK_NOTHROW(run());
    CHECK(number == 2);
    CHECK(opt->empty());
    CHECK(calls == 0);
    args = {"-n", "3"};
    CHECK_NOTHROW(run());
    CHECK(number == 3);
    CHECK(calls > 0);
}

TEST_CASE_METHOD(TApp, "defaultValCheckDeferredFromStream", "[app]") {
    int number{7};
    auto *opt = app.add_option("--number", number)->default_val_deferred(0)->check(CLI::PositiveNumber);
    std::istringstream invalid;
    CHECK_THROWS_AS(app.parse_from_stream(invalid), CLI::ValidationError);
    CHECK(number == 7);

    std::istringstream supplied("number=3\n");
    CHECK_NOTHROW(app.parse_from_stream(supplied));
    CHECK(number == 3);
    CHECK(opt->count() == 1);

    app.clear();
    opt->default_val_deferred(2);
    std::istringstream valid;
    CHECK_NOTHROW(app.parse_from_stream(valid));
    CHECK(number == 2);
    CHECK(opt->empty());
}

TEST_CASE_METHOD(TApp, "defaultStrReplacesDeferredDefaultVal", "[app]") {
    int number{7};
    auto *opt = app.add_option("-n", number)->check(CLI::PositiveNumber)->default_val_deferred(0);
    opt->default_str("2");
    CHECK_NOTHROW(run());
    CHECK(number == 7);
    CHECK(opt->as<int>() == 2);
}

TEST_CASE_METHOD(TApp, "captureDefaultStrReplacesDeferredDefaultVal", "[app]") {
    int number{7};
    auto *opt = app.add_option("-n", number)->check(CLI::PositiveNumber)->default_val_deferred(0);
    opt->capture_default_str();
    CHECK_NOTHROW(run());
    CHECK(number == 7);
    CHECK(opt->get_default_str() == "7");
    CHECK(opt->as<int>() == 7);
}

TEST_CASE_METHOD(TApp, "defaultValUsesFinalDelimiterSettings", "[app]") {
    const bool force = GENERATE(false, true);
    int number{7};
    auto *opt = app.add_option("-n", number)->force_callback(force)->default_val_deferred("2,3");
    opt->delimiter(',')->take_last();
    app.clear();
    run();
    CHECK(number == 3);
    CHECK(opt->empty());
    CHECK(opt->as<int>() == 3);

    opt->default_val_deferred("4;5")->delimiter(';');
    run();
    CHECK(number == 5);
    CHECK(opt->empty());
    CHECK(opt->as<int>() == 5);
}

TEST_CASE_METHOD(TApp, "defaultValResultsUseReducedDefaultWithoutCallback", "[app]") {
    int number{7};
    auto *opt = app.add_option("-n", number)
                    ->run_callback_for_default(false)
                    ->take_last()
                    ->delimiter(',')
                    ->default_val_deferred("2,3");
    CHECK_NOTHROW(run());
    CHECK(number == 7);
    CHECK(opt->as<int>() == 3);
    CHECK(opt->empty());
}

TEST_CASE_METHOD(TApp, "defaultValCacheDoesNotReplaceParsedResults", "[app]") {
    const bool force = GENERATE(false, true);
    int number{7};
    auto *opt = app.add_option("-n", number)->take_last()->force_callback(force);
    args = {"-n", "2", "-n", "3"};
    run();
    CHECK(opt->as<int>() == 3);
    opt->default_val_deferred(4);
    CHECK(opt->as<int>() == 3);

    args.clear();
    run();
    CHECK(number == 4);
    CHECK(opt->as<int>() == 4);
    opt->default_val_deferred(5);
    CHECK(opt->as<int>() == 5);
    opt->default_str("6");
    CHECK(opt->as<int>() == 6);
}

TEST_CASE_METHOD(TApp, "defaultValCallbackRunsOnlyForFallback", "[app]") {
    int calls{0};
    int number{0};
    auto *opt = app.add_option_function<int>("-n",
                                             [&](int value) {
                                                 ++calls;
                                                 number = value;
                                             })
                    ->run_callback_for_default()
                    ->default_val_deferred(2);
    CHECK(calls == 0);
    run();
    CHECK(calls == 1);
    CHECK(number == 2);
    CHECK(opt->empty());

    args = {"-n", "3"};
    run();
    CHECK(calls == 2);
    CHECK(number == 3);
    CHECK(opt->count() == 1);
}

TEST_CASE_METHOD(TApp, "defaultValSkippedForHelpAndDisabledGroups", "[app]") {
    const bool force = GENERATE(false, true);
    SECTION("Help") {
        app.add_option("-n")->default_val_deferred(0)->check(CLI::PositiveNumber)->force_callback(force);
        args = {"--help"};
        CHECK_THROWS_AS(run(), CLI::CallForHelp);
    }
    SECTION("Disabled group") {
        auto *group = app.add_option_group("group")->disabled();
        group->add_option("-n")->default_val_deferred(0)->check(CLI::PositiveNumber)->force_callback(force);
        CHECK_NOTHROW(run());
    }
    SECTION("Inactive subcommand") {
        auto *command = app.add_subcommand("command");
        command->add_option("-n")->default_val_deferred(0)->check(CLI::PositiveNumber)->force_callback(force);
        CHECK_NOTHROW(run());
    }
}

TEST_CASE_METHOD(TApp, "defaultValSkippedForEnvironmentAndConfig", "[app]") {
    const bool force = GENERATE(false, true);
    const auto priority =
        GENERATE(CLI::CallbackPriority::FirstPreHelp, CLI::CallbackPriority::First, CLI::CallbackPriority::Normal);
    INFO("force := " << force << ", priority := " << static_cast<int>(priority));
    int number{7};
    auto *opt = app.add_option("--number", number)
                    ->check(CLI::PositiveNumber)
                    ->force_callback(force)
                    ->callback_priority(priority);
    opt->default_val_deferred(0);
    SECTION("Environment") {
        opt->envname("CLI11_TEST_DEFAULT_OVERRIDE");
        put_env("CLI11_TEST_DEFAULT_OVERRIDE", "3");
        CHECK_NOTHROW(run());
        unset_env("CLI11_TEST_DEFAULT_OVERRIDE");
    }
    SECTION("Config file") {
        TempFile file{"default_override.ini"};
        std::ofstream output(file);
        output << "number=3\n";
        output.close();
        app.set_config("--config");
        args = {"--config", file};
        CHECK_NOTHROW(run());
    }
    CHECK(number == 3);
    CHECK(opt->count() == 1);
}

TEST_CASE_METHOD(TApp, "defaultValInImmediateSubcommands", "[app]") {
    int number{7};
    auto *command = app.add_subcommand("command")->immediate_callback()->configurable();
    auto *opt = command->add_option("--number", number)->default_val_deferred(0)->check(CLI::PositiveNumber);
    SECTION("Command line") {
        args = {"command", "--number", "3"};
        CHECK_NOTHROW(run());
        CHECK(number == 3);
    }
    SECTION("Environment") {
        opt->envname("CLI11_TEST_DEFAULT_OVERRIDE");
        put_env("CLI11_TEST_DEFAULT_OVERRIDE", "3");
        args = {"command"};
        CHECK_NOTHROW(run());
        unset_env("CLI11_TEST_DEFAULT_OVERRIDE");
        CHECK(number == 3);
    }
    SECTION("Config section with environment override") {
        opt->envname("CLI11_TEST_DEFAULT_OVERRIDE");
        put_env("CLI11_TEST_DEFAULT_OVERRIDE", "3");
        std::istringstream input("[command]\n");
        CHECK_NOTHROW(app.parse_from_stream(input));
        unset_env("CLI11_TEST_DEFAULT_OVERRIDE");
        CHECK(number == 3);
    }
    SECTION("Default is used") {
        args = {"command"};
        CHECK_THROWS_AS(run(), CLI::ValidationError);
        CHECK(number == 7);
    }
}

#if defined(CLI11_HAS_STRING_VIEW)
TEST_CASE_METHOD(TApp, "defaultValKeepsBoundViewAlive", "[app]") {
    const bool force = GENERATE(false, true);
    const std::string value = "a default value longer than the small string buffer";
    std::string_view view;
    auto *opt = app.add_option("--value", view)->force_callback(force)->default_val_deferred(value);
    CHECK(view.empty());
    run();
    CHECK(view == value);
    CHECK(opt->empty());
    const char *stored = view.data();
    CHECK(opt->as<std::string>() == value);
    CHECK(opt->as<std::string_view>().data() == stored);
    CHECK(view.data() == stored);
    CHECK(view == value);
    run();
    CHECK(view == value);
    CHECK(opt->empty());
}
#endif

TEST_CASE_METHOD(TApp, "defaultValRemainsImmediateInAllCallbackModes", "[app]") {
    const bool run_default = GENERATE(false, true);
    const bool trigger = GENERATE(false, true);
    INFO("run_default := " << run_default << ", trigger := " << trigger);
    int number{7};
    auto *opt = app.add_option("-n", number)
                    ->run_callback_for_default(run_default)
                    ->trigger_on_parse(trigger)
                    ->check(CLI::PositiveNumber);
    CHECK_THROWS_AS(opt->default_val(0), CLI::ValidationError);
    CHECK(number == 7);
    REQUIRE_NOTHROW(opt->default_val(2));
    CHECK(number == ((run_default && !trigger) ? 2 : 7));
    CHECK(opt->empty());
}

TEST_CASE_METHOD(TApp, "defaultValRemainsImmediateInsideParseCallbacks", "[app]") {
    int number{7};
    auto *opt = app.add_option("-n", number)->check(CLI::PositiveNumber);
    SECTION("App callback") {
        app.callback([&]() {
            CHECK_THROWS_AS(opt->default_val(0), CLI::ValidationError);
            CHECK(number == 7);
            REQUIRE_NOTHROW(opt->default_val(4));
            CHECK(number == 4);
        });
        CHECK_NOTHROW(run());
        CHECK(number == 4);
    }
    SECTION("Option callback") {
        app.add_option_function<int>("--set-default", [&](int value) { opt->default_val(value); });
        args = {"--set-default", "0"};
        CHECK_THROWS_AS(run(), CLI::ValidationError);
        CHECK(number == 7);
        args = {"--set-default", "4"};
        CHECK_NOTHROW(run());
        CHECK(number == 4);
    }
}

TEST_CASE_METHOD(TApp, "immediateDefaultReplacesDeferredDefault", "[app]") {
    int number{7};
    auto *opt = app.add_option("-n", number)->check(CLI::PositiveNumber)->default_val_deferred(0);
    REQUIRE_NOTHROW(opt->default_val(4));
    CHECK(number == 4);
    REQUIRE_NOTHROW(run());
    CHECK(number == 4);
    CHECK(opt->empty());
}

TEST_CASE_METHOD(TApp, "invalidImmediateDefaultPreservesDeferredDefault", "[app]") {
    const bool processed = GENERATE(false, true);
    int number{7};
    auto *opt = app.add_option("-n", number)->check(CLI::PositiveNumber)->default_val_deferred(2);
    if(processed) {
        REQUIRE_NOTHROW(run());
        CHECK(opt->as<int>() == 2);
    }
    CHECK_THROWS_AS(opt->default_val(0), CLI::ValidationError);
    CHECK(opt->get_default_str() == "2");
    REQUIRE_NOTHROW(run());
    CHECK(number == 2);
    CHECK(opt->as<int>() == 2);
}

TEST_CASE_METHOD(TApp, "deferredDefaultRegisteredInAppCallbackAppliesNextParse", "[app]") {
    int number{7};
    int callbacks{0};
    auto *opt = app.add_option("-n", number)->check(CLI::PositiveNumber);
    app.callback([&]() {
        if(++callbacks == 1) {
            REQUIRE_NOTHROW(opt->default_val_deferred(0));
            CHECK(number == 7);
        }
    });
    REQUIRE_NOTHROW(run());
    CHECK(number == 7);
    args = {"-n", "3"};
    REQUIRE_NOTHROW(run());
    CHECK(number == 3);
    args.clear();
    CHECK_THROWS_AS(run(), CLI::ValidationError);
    CHECK(callbacks == 2);
}

TEST_CASE_METHOD(TApp, "failedImmediateConversionKeepsProcessedDeferredDefault", "[app]") {
    int number{7};
    auto *opt = app.add_option("-n", number)->default_val_deferred(2);
    REQUIRE_NOTHROW(run());
    CHECK(number == 2);
    CHECK_THROWS_AS(opt->default_val("not a number"), CLI::ConversionError);
    CHECK(opt->get_default_str() == "2");
    CHECK(opt->as<int>() == 2);
    REQUIRE_NOTHROW(run());
    CHECK(number == 2);
}

TEST_CASE_METHOD(TApp, "deferredDefaultDoesNotHideInputConversionErrors", "[app]") {
    int number{7};
    auto *opt = app.add_option("-n", number)->default_val_deferred(2);
    args = {"-n", "not a number"};
    CHECK_THROWS_AS(run(), CLI::ConversionError);
    CHECK(opt->count() == 1);
    args.clear();
    REQUIRE_NOTHROW(run());
    CHECK(number == 2);
    CHECK(opt->empty());
}

TEST_CASE_METHOD(TApp, "emptyDeferredSequenceSkipsCallback", "[app]") {
    int calls{0};
    auto *opt = app.add_option_function<std::vector<int>>("--values", [&](const std::vector<int> &) { ++calls; });
    opt->expected(0, -1)->take_all()->force_callback()->default_val_deferred("[]");
    REQUIRE_NOTHROW(run());
    CHECK(calls == 0);
    CHECK(opt->empty());
}
