// Copyright (c) 2017-2026, University of Cincinnati, developed by Henry Schreiner
// under NSF AWARD 1414736 and by the respective contributors.
// All rights reserved.
//
// SPDX-License-Identifier: BSD-3-Clause

#include "app_helper.hpp"

#include <complex>
#include <cstdint>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

using cx = std::complex<double>;

TEST_CASE_METHOD(TApp, "ComplexOption", "[newparse]") {
    cx comp{1, 2};
    app.add_option("-c,--complex", comp)->capture_default_str();

    args = {"-c", "4", "3"};

    std::string help = app.help();
    CHECK_THAT(help, Contains("1"));
    CHECK_THAT(help, Contains("2"));
    CHECK_THAT(help, Contains("COMPLEX"));

    CHECK(comp.real() == Approx(1));
    CHECK(comp.imag() == Approx(2));

    run();

    CHECK(comp.real() == Approx(4));
    CHECK(comp.imag() == Approx(3));
}

TEST_CASE_METHOD(TApp, "ComplexFloatOption", "[newparse]") {
    std::complex<float> comp{1, 2};
    app.add_option("-c,--complex", comp)->capture_default_str();

    args = {"-c", "4", "3"};

    std::string help = app.help();
    CHECK_THAT(help, Contains("1"));
    CHECK_THAT(help, Contains("2"));
    CHECK_THAT(help, Contains("COMPLEX"));

    CHECK(comp.real() == Approx(1));
    CHECK(comp.imag() == Approx(2));

    run();

    CHECK(comp.real() == Approx(4));
    CHECK(comp.imag() == Approx(3));
}

TEST_CASE_METHOD(TApp, "ComplexWithDelimiterOption", "[newparse]") {
    cx comp{1, 2};
    app.add_option("-c,--complex", comp)->capture_default_str()->delimiter('+');

    args = {"-c", "4+3i"};

    std::string help = app.help();
    CHECK_THAT(help, Contains("1"));
    CHECK_THAT(help, Contains("2"));
    CHECK_THAT(help, Contains("COMPLEX"));

    CHECK(comp.real() == Approx(1));
    CHECK(comp.imag() == Approx(2));

    run();

    CHECK(comp.real() == Approx(4));
    CHECK(comp.imag() == Approx(3));

    args = {"-c", "5+-3i"};
    run();

    CHECK(comp.real() == Approx(5));
    CHECK(comp.imag() == Approx(-3));

    args = {"-c", "6", "-4i"};
    run();

    CHECK(comp.real() == Approx(6));
    CHECK(comp.imag() == Approx(-4));
}

TEST_CASE_METHOD(TApp, "ComplexIgnoreIOption", "[newparse]") {
    cx comp{1, 2};
    app.add_option("-c,--complex", comp);

    args = {"-c", "4", "3i"};

    run();

    CHECK(comp.real() == Approx(4));
    CHECK(comp.imag() == Approx(3));
}

TEST_CASE_METHOD(TApp, "ComplexSingleArgOption", "[newparse]") {
    cx comp{1, 2};
    app.add_option("-c,--complex", comp);

    args = {"-c", "4"};
    run();
    CHECK(comp.real() == Approx(4));
    CHECK(comp.imag() == Approx(0));

    args = {"-c", "4-2i"};
    run();
    CHECK(comp.real() == Approx(4));
    CHECK(comp.imag() == Approx(-2));
    args = {"-c", "4+2i"};
    run();
    CHECK(comp.real() == Approx(4));
    CHECK(comp.imag() == Approx(2));

    args = {"-c", "-4+2j"};
    run();
    CHECK(comp.real() == Approx(-4));
    CHECK(comp.imag() == Approx(2));

    args = {"-c", "-4.2-2j"};
    run();
    CHECK(comp.real() == Approx(-4.2));
    CHECK(comp.imag() == Approx(-2));

    args = {"-c", "-4.2-2.7i"};
    run();
    CHECK(comp.real() == Approx(-4.2));
    CHECK(comp.imag() == Approx(-2.7));
}

TEST_CASE_METHOD(TApp, "ComplexSingleImagOption", "[newparse]") {
    cx comp{1, 2};
    app.add_option("-c,--complex", comp);

    args = {"-c", "4j"};
    run();
    CHECK(comp.real() == Approx(0));
    CHECK(comp.imag() == Approx(4));

    args = {"-c", "-4j"};
    run();
    CHECK(comp.real() == Approx(0));
    CHECK(comp.imag() == Approx(-4));
    args = {"-c", "-4"};
    run();
    CHECK(comp.real() == Approx(-4));
    CHECK(comp.imag() == Approx(0));
    args = {"-c", "+4"};
    run();
    CHECK(comp.real() == Approx(4));
    CHECK(comp.imag() == Approx(0));
}

TEST_CASE_METHOD(TApp, "ComplexSingleArgExponentOption", "[newparse]") {
    cx comp{1, 2};
    app.add_option("-c,--complex", comp);

    args = {"-c", "1+2e-3i"};
    run();
    CHECK(comp.real() == Approx(1));
    CHECK(comp.imag() == Approx(2e-3));

    args = {"-c", "1.5e-1-2.5e-1i"};
    run();
    CHECK(comp.real() == Approx(0.15));
    CHECK(comp.imag() == Approx(-0.25));

    args = {"-c", "-1e-2-3e-2j"};
    run();
    CHECK(comp.real() == Approx(-1e-2));
    CHECK(comp.imag() == Approx(-3e-2));

    args = {"-c", "1.5E+2-3E+1j"};
    run();
    CHECK(comp.real() == Approx(150));
    CHECK(comp.imag() == Approx(-30));

    args = {"-c", "2e-3i"};
    run();
    CHECK(comp.real() == Approx(0));
    CHECK(comp.imag() == Approx(2e-3));

    args = {"-c", "1e-5"};
    run();
    CHECK(comp.real() == Approx(1e-5));
    CHECK(comp.imag() == Approx(0));

    args = {"-c", "1+2e-3+4i"};
    CHECK_THROWS_AS(run(), CLI::ConversionError);
}

/// Simple class containing two strings useful for testing lexical cast and conversions
class spair {
  public:
    spair() = default;
    spair(std::string s1, std::string s2) : first(std::move(s1)), second(std::move(s2)) {}
    std::string first{};
    std::string second{};
};

// Example of a custom converter that can be used to add new parsing options.
// It will be found via argument-dependent lookup, so should be in the same namespace as the `spair` type.
bool lexical_cast(const std::string &input, spair &output) {
    auto sep = input.find_first_of(':');
    if((sep == std::string::npos) && (sep > 0)) {
        return false;
    }
    output = {input.substr(0, sep), input.substr(sep + 1)};
    return true;
}

TEST_CASE_METHOD(TApp, "custom_string_converter", "[newparse]") {
    spair val;
    app.add_option("-d,--dual_string", val);

    args = {"-d", "string1:string2"};

    run();
    CHECK("string1" == val.first);
    CHECK("string2" == val.second);
}

TEST_CASE_METHOD(TApp, "custom_string_converterFail", "[newparse]") {
    spair val;
    app.add_option("-d,--dual_string", val);

    args = {"-d", "string2"};

    CHECK_THROWS_AS(run(), CLI::ConversionError);
}

/// Wrapper with an inconvenient interface
template <class T> class badlywrapped {
  public:
    badlywrapped() : value() {}

    CLI11_NODISCARD T get() const { return value; }

    void set(T val) { value = val; }

  private:
    T value;
};

// Example of a custom converter for a template type.
// It will be found via argument-dependent lookup, so should be in the same namespace as the `badlywrapped` type.
template <class T> bool lexical_cast(const std::string &input, badlywrapped<T> &output) {
    // This using declaration lets us use an unqualified call to lexical_cast below. This is important because
    // unqualified call finds the proper overload via argument-dependent lookup, and thus it will be able to find
    // an overload for `spair` type, which is not in `CLI::detail`.
    using CLI::detail::lexical_cast;

    T value;
    if(!lexical_cast(input, value))
        return false;
    output.set(value);
    return true;
}

TEST_CASE_METHOD(TApp, "custom_string_converter_flag", "[newparse]") {
    badlywrapped<bool> val;
    std::vector<badlywrapped<bool>> vals;
    app.add_flag("-1", val);
    app.add_flag("-2", vals);

    val.set(false);
    args = {"-1"};
    run();
    CHECK(true == val.get());

    args = {"-2", "-2"};
    run();
    CHECK(2 == vals.size());
    CHECK(true == vals[0].get());
    CHECK(true == vals[1].get());
}

TEST_CASE_METHOD(TApp, "custom_string_converter_adl", "[newparse]") {
    // This test checks that the lexical_cast calls route as expected.
    badlywrapped<spair> val;

    app.add_option("-d,--dual_string", val);

    args = {"-d", "string1:string2"};

    run();
    CHECK("string1" == val.get().first);
    CHECK("string2" == val.get().second);
}

/// Another wrapper to test that specializing CLI::detail::lexical_cast works
struct anotherstring {
    anotherstring() = default;
    std::string s{};
};

// This is a custom converter done via specializing the CLI::detail::lexical_cast template. This was the recommended
// mechanism for extending the library before, so we need to test it. Don't do this in your code, use
// argument-dependent lookup as outlined in the examples for spair and template badlywrapped.
namespace CLI {
namespace detail {
template <> bool lexical_cast<anotherstring>(const std::string &input, anotherstring &output) {
    bool result = lexical_cast(input, output.s);
    if(result)
        output.s += "!";
    return result;
}
}  // namespace detail
}  // namespace CLI

TEST_CASE_METHOD(TApp, "custom_string_converter_specialize", "[newparse]") {
    anotherstring s;

    app.add_option("-s", s);

    args = {"-s", "something"};

    run();
    CHECK("something!" == s.s);
}

/// Yet another wrapper to test that overloading lexical_cast with enable_if works.
struct yetanotherstring {
    yetanotherstring() = default;
    std::string s{};
};

template <class T> struct is_my_lexical_cast_enabled : std::false_type {};

template <> struct is_my_lexical_cast_enabled<yetanotherstring> : std::true_type {};

template <class T, CLI::enable_if_t<is_my_lexical_cast_enabled<T>::value, CLI::detail::enabler> = CLI::detail::dummy>
bool lexical_cast(const std::string &input, T &output) {
    output.s = input;
    return true;
}

TEST_CASE_METHOD(TApp, "custom_string_converter_adl_enable_if", "[newparse]") {
    yetanotherstring s;

    app.add_option("-s", s);

    args = {"-s", "something"};

    run();
    CHECK("something" == s.s);
}

/// simple class to wrap another  with a very specific type constructor and assignment operators to test out some of the
/// option assignments
template <class X> class objWrapper {
  public:
    objWrapper() = default;
    explicit objWrapper(X obj) : val_{std::move(obj)} {};
    objWrapper(const objWrapper &ow) = default;
    template <class TT> objWrapper(const TT &obj) = delete;
    objWrapper &operator=(const objWrapper &) = default;
    // noexcept not allowed below by GCC 4.8
    objWrapper &operator=(objWrapper &&) = default;  // NOLINT(performance-noexcept-move-constructor)
    // delete all other assignment operators
    template <typename TT> void operator=(TT &&obj) = delete;

    CLI11_NODISCARD const X &value() const { return val_; }

  private:
    X val_{};
};

/// simple class to wrap another  with a very specific type constructor and assignment operators to test out some of the
/// option assignments
template <class X> class objWrapperRestricted {
  public:
    objWrapperRestricted() = default;
    explicit objWrapperRestricted(int val) : val_{val} {};
    objWrapperRestricted(const objWrapperRestricted &) = delete;
    objWrapperRestricted(objWrapperRestricted &&) = delete;
    objWrapperRestricted &operator=(const objWrapperRestricted &) = delete;
    objWrapperRestricted &operator=(objWrapperRestricted &&) = delete;

    objWrapperRestricted &operator=(int val) {
        val_ = val;
        return *this;
    }
    CLI11_NODISCARD const X &value() const { return val_; }

  private:
    X val_{};
};

// I think there is a bug with the is_assignable in visual studio 2015 it is fixed in later versions
// so this test will not compile in that compiler
#if !defined(_MSC_VER) || _MSC_VER >= 1910

static_assert(CLI::detail::is_direct_constructible<objWrapper<std::string>, std::string>::value,
              "string wrapper isn't properly constructible");

static_assert(!std::is_assignable<objWrapper<std::string>, std::string>::value,
              "string wrapper is improperly assignable");
TEST_CASE_METHOD(TApp, "stringWrapper", "[newparse]") {
    objWrapper<std::string> sWrapper;
    app.add_option("-v", sWrapper);
    args = {"-v", "string test"};

    run();

    CHECK("string test" == sWrapper.value());
}

static_assert(CLI::detail::is_direct_constructible<objWrapper<double>, double>::value,
              "double wrapper isn't properly assignable");

static_assert(!CLI::detail::is_direct_constructible<objWrapper<double>, int>::value,
              "double wrapper can be assigned from int");

static_assert(!CLI::detail::is_istreamable<objWrapper<double>>::value,
              "double wrapper is input streamable and it shouldn't be");

TEST_CASE_METHOD(TApp, "doubleWrapper", "[newparse]") {
    objWrapper<double> dWrapper;
    app.add_option("-v", dWrapper);
    args = {"-v", "2.36"};

    run();

    CHECK(2.36 == dWrapper.value());

    args = {"-v", "thing"};

    CHECK_THROWS_AS(run(), CLI::ConversionError);
}

TEST_CASE_METHOD(TApp, "intWrapperRestricted", "[newparse]") {
    objWrapperRestricted<double> dWrapper;
    app.add_option("-v", dWrapper);
    args = {"-v", "4"};

    run();

    CHECK(4.0 == dWrapper.value());

    args = {"-v", "thing"};

    CHECK_THROWS_AS(run(), CLI::ConversionError);

    args = {"-v", ""};

    run();

    CHECK(0.0 == dWrapper.value());
}

static_assert(CLI::detail::is_direct_constructible<objWrapper<int>, int>::value,
              "int wrapper is not constructible from int64");

static_assert(!CLI::detail::is_direct_constructible<objWrapper<int>, double>::value,
              "int wrapper is constructible from double");

static_assert(!CLI::detail::is_istreamable<objWrapper<int>>::value,
              "int wrapper is input streamable and it shouldn't be");

TEST_CASE_METHOD(TApp, "intWrapper", "[newparse]") {
    objWrapper<int> iWrapper;
    app.add_option("-v", iWrapper);
    args = {"-v", "45"};

    run();

    CHECK(45 == iWrapper.value());
    args = {"-v", "thing"};

    CHECK_THROWS_AS(run(), CLI::ConversionError);
}

static_assert(!CLI::detail::is_direct_constructible<objWrapper<float>, int>::value,
              "float wrapper is constructible from int");
static_assert(!CLI::detail::is_direct_constructible<objWrapper<float>, double>::value,
              "float wrapper is constructible from double");

static_assert(!CLI::detail::is_istreamable<objWrapper<float>>::value,
              "float wrapper is input streamable and it shouldn't be");

TEST_CASE_METHOD(TApp, "floatWrapper", "[newparse]") {
    objWrapper<float> iWrapper;
    app.add_option<objWrapper<float>, float>("-v", iWrapper);
    args = {"-v", "45.3"};

    run();

    CHECK(45.3f == iWrapper.value());
    args = {"-v", "thing"};

    CHECK_THROWS_AS(run(), CLI::ConversionError);
}

#endif
/// simple class to wrap another  with a very specific type constructor to test out some of the option assignments
class dobjWrapper {
  public:
    dobjWrapper() = default;
    explicit dobjWrapper(double obj) : dval_{obj} {};
    explicit dobjWrapper(int obj) : ival_{obj} {};

    CLI11_NODISCARD double dvalue() const { return dval_; }
    CLI11_NODISCARD int ivalue() const { return ival_; }

  private:
    double dval_{0.0};
    int ival_{0};
};

TEST_CASE_METHOD(TApp, "dobjWrapper", "[newparse]") {
    dobjWrapper iWrapper;
    app.add_option("-v", iWrapper);
    args = {"-v", "45"};

    run();

    CHECK(45 == iWrapper.ivalue());
    CHECK(0.0 == iWrapper.dvalue());

    args = {"-v", "thing"};

    CHECK_THROWS_AS(run(), CLI::ConversionError);
    iWrapper = dobjWrapper{};

    args = {"-v", "45.1"};

    run();
    CHECK(0 == iWrapper.ivalue());
    CHECK(45.1 == iWrapper.dvalue());
}

/// simple class to wrap another  with a very specific type constructor and assignment operators to test out some of the
/// option assignments
template <class X> class AobjWrapper {
  public:
    AobjWrapper() = default;
    // delete all other constructors
    template <class TT> AobjWrapper(TT &&obj) = delete;
    // single assignment operator
    AobjWrapper &operator=(X val) {
        val_ = val;
        return *this;
    }
    // delete all other assignment operators
    template <typename TT> void operator=(TT &&obj) = delete;

    CLI11_NODISCARD const X &value() const { return val_; }

  private:
    X val_{};
};

static_assert(std::is_assignable<AobjWrapper<std::uint16_t> &, std::uint16_t>::value,
              "AobjWrapper not assignable like it should be ");

TEST_CASE_METHOD(TApp, "uint16Wrapper", "[newparse]") {
    AobjWrapper<std::uint16_t> sWrapper;
    app.add_option<AobjWrapper<std::uint16_t>, std::uint16_t>("-v", sWrapper);
    args = {"-v", "9"};

    run();

    CHECK(9u == sWrapper.value());
    args = {"-v", "thing"};

    CHECK_THROWS_AS(run(), CLI::ConversionError);

    args = {"-v", "72456245754"};

    CHECK_THROWS_AS(run(), CLI::ConversionError);

    args = {"-v", "-3"};

    CHECK_THROWS_AS(run(), CLI::ConversionError);
}

template <class T> class SimpleWrapper {
  public:
    SimpleWrapper() = default;

    explicit SimpleWrapper(T initial) : val_{std::move(initial)} {};
    T &getRef() { return val_; }
    using value_type = T;

  private:
    T val_{};
};

TEST_CASE_METHOD(TApp, "wrapperInt", "[newparse]") {
    SimpleWrapper<int> wrap;
    app.add_option("--val", wrap);
    args = {"--val", "2"};

    run();
    CHECK(2 == wrap.getRef());
}

TEST_CASE_METHOD(TApp, "wrapperString", "[newparse]") {
    SimpleWrapper<std::string> wrap;
    app.add_option("--val", wrap);
    args = {"--val", "str"};

    run();
    CHECK("str" == wrap.getRef());
}

TEST_CASE_METHOD(TApp, "wrapperVector", "[newparse]") {
    SimpleWrapper<std::vector<int>> wrap;
    app.add_option("--val", wrap);
    args = {"--val", "1", "2", "3", "4"};

    run();
    auto v1 = wrap.getRef();
    auto v2 = std::vector<int>{1, 2, 3, 4};
    CHECK(v2 == v1);
}

TEST_CASE_METHOD(TApp, "wrapperwrapperString", "[newparse]") {
    SimpleWrapper<SimpleWrapper<std::string>> wrap;
    app.add_option("--val", wrap);
    args = {"--val", "arg"};

    run();
    auto v1 = wrap.getRef().getRef();
    const auto *v2 = "arg";
    CHECK(v2 == v1);
}

TEST_CASE_METHOD(TApp, "wrapperwrapperVector", "[newparse]") {
    SimpleWrapper<SimpleWrapper<std::vector<int>>> wrap;
    auto *opt = app.add_option("--val", wrap);
    args = {"--val", "1", "2", "3", "4"};

    run();
    auto v1 = wrap.getRef().getRef();
    auto v2 = std::vector<int>{1, 2, 3, 4};
    CHECK(v2 == v1);
    opt->type_size(0, 5);

    args = {"--val"};

    run();
    CHECK(wrap.getRef().getRef().empty());

    args = {"--val", "happy", "sad"};

    CHECK_THROWS_AS(run(), CLI::ConversionError);
}

TEST_CASE_METHOD(TApp, "wrapperComplex", "[newparse]") {
    SimpleWrapper<std::complex<double>> wrap;
    app.add_option("--val", wrap);
    args = {"--val", "1", "2"};

    run();
    auto &v1 = wrap.getRef();
    auto v2 = std::complex<double>{1, 2};
    CHECK(v2.real() == v1.real());
    CHECK(v2.imag() == v1.imag());
    args = {"--val", "1.4-4j"};

    run();
    v2 = std::complex<double>{1.4, -4};
    CHECK(v2.real() == v1.real());
    CHECK(v2.imag() == v1.imag());
}

TEST_CASE_METHOD(TApp, "vectorComplex", "[newparse]") {
    std::vector<std::complex<double>> vcomplex;
    app.add_option("--val", vcomplex);
    args = {"--val", "1", "2", "--val", "1.4-4j"};

    run();

    REQUIRE(2U == vcomplex.size());
    CHECK(1.0 == vcomplex[0].real());
    CHECK(2.0 == vcomplex[0].imag());
    CHECK(1.4 == vcomplex[1].real());
    CHECK(-4.0 == vcomplex[1].imag());
}

// Added regression tests to test changes implemented in Error.hpp to solve issue 984
// Tests for argumentMismatch
TEST_CASE("Issue984: direct argument counts are preserved", "[issue984]") {
    using Mismatch = CLI::ArgumentMismatch;

    const Mismatch exact("--numbers", 3, 1);
    const auto &exact_details = exact.get_details();
    CHECK(exact_details.reason == Mismatch::Reason::Exact);
    CHECK(exact_details.option_name == "--numbers");
    CHECK(exact_details.has_count);
    CHECK(exact_details.count == 3);
    CHECK(exact_details.has_received);
    CHECK(exact_details.received == 1);
    CHECK(std::string(exact.what()) == "Expected exactly 3 arguments to --numbers, got 1");
    CHECK(exact.get_exit_code() == static_cast<int>(CLI::ExitCodes::ArgumentMismatch));

    const Mismatch minimum("--numbers", -3, 1);
    CHECK(minimum.get_details().reason == Mismatch::Reason::AtLeast);
    CHECK(minimum.get_details().count == 3);
    CHECK(minimum.get_details().received == 1);
    CHECK(std::string(minimum.what()) == "Expected at least 3 arguments to --numbers, got 1");

    // Legacy constructor has no structured information
    const Mismatch legacy("Original message");
    CHECK(legacy.get_details().reason == Mismatch::Reason::Unknown);
    CHECK_FALSE(legacy.get_details().has_count);
    CHECK_FALSE(legacy.get_details().has_received);
    CHECK(std::string(legacy.what()) == "Original message");
}

TEST_CASE("Issue984: AtLeast and AtMost preserve limits", "[issue984]") {
    using Mismatch = CLI::ArgumentMismatch;

    const auto too_few = Mismatch::AtLeast("--numbers", 3, 1);
    const auto &few = too_few.get_details();
    CHECK(few.reason == Mismatch::Reason::AtLeast);
    CHECK(few.option_name == "--numbers");
    CHECK(few.has_count);
    CHECK(few.count == 3);
    CHECK(few.has_received);
    CHECK(few.received == 1);
    CHECK(std::string(too_few.what()) == "--numbers: At least 3 required but received 1");

    const auto too_many = Mismatch::AtMost("--numbers", 3, 5);
    const auto &many = too_many.get_details();
    CHECK(many.reason == Mismatch::Reason::AtMost);
    CHECK(many.option_name == "--numbers");
    CHECK(many.has_count);
    CHECK(many.count == 3);
    CHECK(many.has_received);
    CHECK(many.received == 5);
    CHECK(std::string(too_many.what()) == "--numbers: At most 3 required but received 5");

    // FlagOverride has no argument-count information
    const auto flag = Mismatch::FlagOverride("--verbose");
    const auto &flag_details = flag.get_details();
    CHECK(flag_details.reason == Mismatch::Reason::FlagOverride);
    CHECK(flag_details.option_name == "--verbose");
    CHECK_FALSE(flag_details.has_count);
    CHECK_FALSE(flag_details.has_received);
    CHECK(std::string(flag.what()) == "--verbose was given a disallowed flag override");
}

TEST_CASE("Issue984: typed errors preserve their type context", "[issue984]") {
    using Mismatch = CLI::ArgumentMismatch;

    const auto typed = Mismatch::TypedAtLeast("--numbers", 2, "INT");
    const auto &typed_details = typed.get_details();
    CHECK(typed_details.reason == Mismatch::Reason::TypedAtLeast);
    CHECK(typed_details.option_name == "--numbers");
    CHECK(typed_details.has_count);
    CHECK(typed_details.count == 2);
    CHECK(typed_details.type_name == "INT");
    CHECK_FALSE(typed_details.has_received);
    CHECK(std::string(typed.what()) == "--numbers: 2 required INT missing");

    const auto partial = Mismatch::PartialType("--point", 2, "INT");
    const auto &partial_details = partial.get_details();
    CHECK(partial_details.reason == Mismatch::Reason::PartialType);
    CHECK(partial_details.option_name == "--point");
    CHECK(partial_details.has_count);
    CHECK(partial_details.count == 2);
    CHECK(partial_details.type_name == "INT");
    CHECK_FALSE(partial_details.has_received);
    CHECK(std::string(partial.what()) == "--point: INT only partially specified: 2 required for each element");
}

TEST_CASE_METHOD(TApp, "Issue984: real parsing error preserves context", "[issue984]") {
    std::vector<int> numbers;

    app.add_option("--numbers", numbers)->expected(3);
    args = {"--numbers", "10"};

    try {
        run();
        FAIL("Expected an ArgumentMismatch");
    } catch(const CLI::ArgumentMismatch &error) {
        const auto &details = error.get_details();

        CHECK(details.reason == CLI::ArgumentMismatch::Reason::AtLeast);

        CHECK(details.option_name == "--numbers");

        CHECK(details.has_count);
        CHECK(details.count == 3);

        CHECK(details.has_received);
        CHECK(details.received == 1);

        CHECK(details.type_name.empty());
    }
}

// Test that shows applications can access information to produce custom messages
TEST_CASE("Issue984: failure_message uses structured data", "[issue984]") {
    CLI::App app{"Issue984 integration test"};
    std::vector<int> numbers;
    app.add_option("--numbers", numbers)->expected(3);

    bool formatter_called = false;
    const CLI::ArgumentMismatch *caught_error = nullptr;

    app.failure_message([&formatter_called, &caught_error](const CLI::App *current_app, const CLI::Error &error) {
        formatter_called = true;

        const auto *mismatch = (caught_error == &error) ? caught_error : nullptr;

        if(mismatch != nullptr) {
            const auto &details = mismatch->get_details();

            if(details.reason == CLI::ArgumentMismatch::Reason::AtLeast && details.has_count && details.has_received) {
                return std::string("Please provide at least ") + std::to_string(details.count) + " numbers for " +
                       details.option_name + ". You provided only " + std::to_string(details.received) + ".\n";
            }
        }

        return CLI::FailureMessage::simple(current_app, error);
    });

    try {
        const char *argv[] = {"issue984-demo", "--numbers", "10"};
        app.parse(3, argv);
        FAIL("Expected a CLI::ArgumentMismatch exception");
    } catch(const CLI::ArgumentMismatch &error) {
        caught_error = &error;

        std::ostringstream out;
        std::ostringstream err;

        const int exit_code = app.exit(error, out, err);

        caught_error = nullptr;

        CHECK(formatter_called);
        CHECK(exit_code == static_cast<int>(CLI::ExitCodes::ArgumentMismatch));
        CHECK(out.str().empty());
        CHECK(err.str() == "Please provide at least 3 numbers for --numbers. You provided only 1.\n");
    }
}

// Next 5 tests Below are for testing ConversionError
// ConversionError also retains error context for custom formatting.

TEST_CASE("Issue984: ConversionError retains invalid value", "[issue984]") {
    using Conversion = CLI::ConversionError;
    const Conversion error("abc", "--age");
    const auto &details = error.get_details();

    CHECK(details.reason == Conversion::Reason::ValueNotAllowed);
    CHECK(details.option_name == "--age");
    CHECK(details.has_invalid_value);
    CHECK(details.invalid_value == "abc");
    CHECK_FALSE(details.has_input_values);
    CHECK(std::string(error.what()) == "The value abc is not an allowed value for --age");
    CHECK(error.get_exit_code() == static_cast<int>(CLI::ExitCodes::ConversionError));
}

TEST_CASE("Issue984: ConversionError retains a vector of inputs", "[issue984]") {
    using Conversion = CLI::ConversionError;
    const std::vector<std::string> inputs{"abc", "def"};
    const Conversion error("--values", inputs);
    const auto &details = error.get_details();

    CHECK(details.reason == Conversion::Reason::FailedConversion);
    CHECK(details.option_name == "--values");
    CHECK(details.has_input_values);
    CHECK(details.input_values == inputs);
    CHECK_FALSE(details.has_invalid_value);
    CHECK(std::string(error.what()).find("Could not convert: --values = ") == 0);

    // The presence flag stays true even if the supplied input vector was empty.
    const Conversion empty("--values", std::vector<std::string>{});
    CHECK(empty.get_details().has_input_values);
    CHECK(empty.get_details().input_values.empty());
}

TEST_CASE("Issue984: ConversionError factory reasons and legacy constructor", "[issue984]") {
    using Conversion = CLI::ConversionError;

    const auto flag_error = Conversion::TooManyInputsFlag("--verbose");
    CHECK(flag_error.get_details().reason == Conversion::Reason::TooManyInputsFlag);
    CHECK(flag_error.get_details().option_name == "--verbose");
    CHECK_FALSE(flag_error.get_details().has_invalid_value);
    CHECK_FALSE(flag_error.get_details().has_input_values);
    CHECK(std::string(flag_error.what()) == "--verbose: too many inputs for a flag");

    const auto boolean_error = Conversion::TrueFalse("--enabled");
    CHECK(boolean_error.get_details().reason == Conversion::Reason::TrueFalse);
    CHECK(boolean_error.get_details().option_name == "--enabled");
    CHECK(std::string(boolean_error.what()) == "--enabled: Should be true/false or a number");

    const Conversion message_only("Existing message");
    CHECK(message_only.get_details().reason == Conversion::Reason::Unknown);
    CHECK(message_only.get_details().option_name.empty());
    CHECK_FALSE(message_only.get_details().has_invalid_value);
    CHECK_FALSE(message_only.get_details().has_input_values);
    CHECK(std::string(message_only.what()) == "Existing message");
}

TEST_CASE_METHOD(TApp, "Issue984: real ConversionError retains inputs", "[issue984]") {
    int age = 0;
    app.add_option("--age", age);
    args = {"--age", "abc"};

    try {
        run();
        FAIL("Expected a ConversionError");
    } catch(const CLI::ConversionError &error) {
        const auto &details = error.get_details();
        CHECK(details.reason == CLI::ConversionError::Reason::FailedConversion);
        CHECK(details.option_name == "--age");
        REQUIRE(details.has_input_values);
        REQUIRE(details.input_values.size() == 1);
        CHECK(details.input_values[0] == "abc");
        CHECK_FALSE(details.has_invalid_value);
        CHECK(error.get_exit_code() == static_cast<int>(CLI::ExitCodes::ConversionError));
    }
}

TEST_CASE("Issue984: failure_message customizes real ConversionError", "[issue984]") {
    CLI::App app{"Issue984 conversion integration test"};
    int age = 0;
    app.add_option("--age", age);

    bool formatter_called = false;
    const CLI::ConversionError *caught_error = nullptr;
    app.failure_message([&formatter_called, &caught_error](const CLI::App *current_app, const CLI::Error &error) {
        formatter_called = true;
        const auto *conversion = (caught_error == &error) ? caught_error : nullptr;
        if(conversion != nullptr) {
            const auto &details = conversion->get_details();
            if(details.reason == CLI::ConversionError::Reason::FailedConversion && details.has_input_values &&
               details.input_values.size() == 1) {
                return std::string("Invalid input '") + details.input_values[0] + "' for " + details.option_name +
                       ". Please enter a valid number.\n";
            }
        }
        return CLI::FailureMessage::simple(current_app, error);
    });

    try {
        const char *argv[] = {"issue984-conversion-demo", "--age", "abc"};
        app.parse(3, argv);
        FAIL("Expected a CLI::ConversionError");
    } catch(const CLI::ConversionError &error) {
        caught_error = &error;
        std::ostringstream out;
        std::ostringstream err;
        const int exit_code = app.exit(error, out, err);
        caught_error = nullptr;

        CHECK(formatter_called);
        CHECK(exit_code == static_cast<int>(CLI::ExitCodes::ConversionError));
        CHECK(out.str().empty());
        CHECK(err.str() == "Invalid input 'abc' for --age. Please enter a valid number.\n");
    }
}

// Tests for ExtrasError
TEST_CASE("Issue984: ExtrasError preserves unexpected arguments", "[issue984]") {
    using Extras = CLI::ExtrasError;

    const std::vector<std::string> inputs{"--unknown", "two words"};
    const Extras named("myapp", inputs);
    const auto &details = named.get_details();

    CHECK(details.has_app_name);
    CHECK(details.app_name == "myapp");
    CHECK(details.has_unexpected_args);
    CHECK(details.unexpected_args == inputs);

    CHECK(std::string(named.what()) == "myapp: The following arguments were not expected: --unknown two words");

    CHECK(named.get_exit_code() == static_cast<int>(CLI::ExitCodes::ExtrasError));

    CHECK(named.get_name() == "ExtrasError");

    // Constructor without an application name.
    const Extras unnamed(std::vector<std::string>{"--unknown"});

    CHECK_FALSE(unnamed.get_details().has_app_name);
    CHECK(unnamed.get_details().app_name.empty());
    CHECK(unnamed.get_details().has_unexpected_args);
    REQUIRE(unnamed.get_details().unexpected_args.size() == 1);
    CHECK(unnamed.get_details().unexpected_args[0] == "--unknown");

    CHECK(std::string(unnamed.what()) == "The following argument was not expected: --unknown");

    // Empty information was supplied.
    const Extras empty("", std::vector<std::string>{});

    CHECK(empty.get_details().has_app_name);
    CHECK(empty.get_details().app_name.empty());
    CHECK(empty.get_details().has_unexpected_args);
    CHECK(empty.get_details().unexpected_args.empty());

    // Legacy constructor has no structured information.
    const Extras legacy("Existing message", CLI::ExitCodes::ExtrasError);

    CHECK_FALSE(legacy.get_details().has_app_name);
    CHECK_FALSE(legacy.get_details().has_unexpected_args);
    CHECK(legacy.get_details().unexpected_args.empty());
    CHECK(std::string(legacy.what()) == "Existing message");
}

TEST_CASE("Issue984: real ExtrasError preserves parser context", "[issue984]") {
    CLI::App app{"Issue984 extras integration test"};

    std::vector<std::string> expected{"--unknown", "extra"};

    SECTION("Default extras mode") { app.allow_extras(CLI::ExtrasMode::Error); }

    SECTION("Immediate extras mode") {
        app.allow_extras(CLI::ExtrasMode::ErrorImmediately);
        expected.resize(1);
    }

    try {
        const char *argv[] = {"issue984-extras-demo", "--unknown", "extra"};
        app.parse(3, argv);
        FAIL("Expected an ExtrasError");
    } catch(const CLI::ExtrasError &error) {
        const auto &details = error.get_details();

        CHECK(details.has_app_name);
        CHECK(details.app_name == "issue984-extras-demo");
        CHECK(details.has_unexpected_args);
        CHECK(details.unexpected_args == expected);

        CHECK(error.get_exit_code() == static_cast<int>(CLI::ExitCodes::ExtrasError));
    }
}

TEST_CASE("Issue984: failure_message customizes real ExtrasError", "[issue984]") {
    CLI::App app{"Issue984 extras integration test"};

    bool formatter_called = false;
    const CLI::ExtrasError *caught_error = nullptr;
    app.failure_message([&formatter_called, &caught_error](const CLI::App *current_app, const CLI::Error &error) {
        formatter_called = true;
        const auto *extras = (caught_error == &error) ? caught_error : nullptr;

        if(extras != nullptr) {
            const auto &details = extras->get_details();

            if(details.has_unexpected_args) {
                std::string message = "Unexpected arguments";

                if(details.has_app_name && !details.app_name.empty()) {
                    message += " for " + details.app_name;
                }

                message += ":";

                for(const auto &arg : details.unexpected_args) {
                    message += " [" + arg + "]";
                }

                return message + ".\n";
            }
        }

        return CLI::FailureMessage::simple(current_app, error);
    });

    try {
        const char *argv[] = {"issue984-extras-demo", "--unknown", "extra"};
        app.parse(3, argv);
        FAIL("Expected a CLI::ExtrasError exception");
    } catch(const CLI::ExtrasError &error) {
        caught_error = &error;
        std::ostringstream out;
        std::ostringstream err;

        const int exit_code = app.exit(error, out, err);
        caught_error = nullptr;

        CHECK(formatter_called);

        CHECK(exit_code == static_cast<int>(CLI::ExitCodes::ExtrasError));

        CHECK(out.str().empty());

        CHECK(err.str() == "Unexpected arguments for issue984-extras-demo: [--unknown] [extra].\n");
    }
}

// Tests for RequiredError
TEST_CASE("Issue984: RequiredError preserves named requirements", "[issue984]") {
    using Required = CLI::RequiredError;

    const Required named("--input");
    const auto &details = named.get_details();

    CHECK(details.reason == Required::Reason::MissingNamedItem);
    CHECK(details.item_name == "--input");
    CHECK_FALSE(details.has_min_count);
    CHECK_FALSE(details.has_max_count);
    CHECK_FALSE(details.has_used_count);

    CHECK(std::string(named.what()) == "--input is required");
    CHECK(named.get_exit_code() == static_cast<int>(CLI::ExitCodes::RequiredError));

    // Legacy message-only constructor.
    const Required legacy("Original message", CLI::ExitCodes::RequiredError);

    CHECK(legacy.get_details().reason == Required::Reason::Unknown);
    CHECK(legacy.get_details().item_name.empty());
    CHECK_FALSE(legacy.get_details().has_min_count);
    CHECK_FALSE(legacy.get_details().has_max_count);
    CHECK_FALSE(legacy.get_details().has_used_count);
    CHECK(std::string(legacy.what()) == "Original message");
}

TEST_CASE("Issue984: RequiredError preserves subcommand counts", "[issue984]") {
    using Required = CLI::RequiredError;

    const auto single = Required::Subcommand(1);
    const auto &single_details = single.get_details();

    CHECK(single_details.reason == Required::Reason::SubcommandCount);
    CHECK(single_details.has_min_count);
    CHECK(single_details.min_count == 1);
    CHECK_FALSE(single_details.has_max_count);
    CHECK_FALSE(single_details.has_used_count);
    CHECK(std::string(single.what()) == "A subcommand is required");

    const auto multiple = Required::Subcommand(3, 1);
    const auto &multiple_details = multiple.get_details();

    CHECK(multiple_details.reason == Required::Reason::SubcommandCount);
    CHECK(multiple_details.has_min_count);
    CHECK(multiple_details.min_count == 3);
    CHECK(multiple_details.has_used_count);
    CHECK(multiple_details.used_count == 1);
    CHECK(std::string(multiple.what()) == "Requires at least 3 subcommands");

    // Zero is a known number of selected subcommands.
    const auto zero = Required::Subcommand(1, 0);

    CHECK(zero.get_details().has_used_count);
    CHECK(zero.get_details().used_count == 0);
}

TEST_CASE("Issue984: RequiredError preserves option count requirements", "[issue984]") {
    using Required = CLI::RequiredError;

    const std::string option_list = "--first,--second";

    struct TestData {
        std::size_t min_count;
        std::size_t max_count;
        std::size_t used_count;
        std::string message;
    };

    const TestData cases[] = {
        {1, 1, 0, "Exactly 1 option from [--first,--second] is required"},

        {1, 1, 2, "Exactly 1 option from [--first,--second] is required but 2 were given"},

        {1, 0, 0, "At least 1 option from [--first,--second] is required"},

        {2, 0, 1, "Requires at least 2 options used but only 1 were given from [--first,--second]"},

        {0, 1, 2, "Requires at most 1 options be given from [--first,--second]"},

        {0, 2, 3, "Requires at most 2 options be used but 3 were given from [--first,--second]"}};

    for(const auto &test : cases) {
        const auto error = Required::Option(test.min_count, test.max_count, test.used_count, option_list);

        const auto &details = error.get_details();

        CHECK(details.reason == Required::Reason::OptionCount);

        CHECK(details.has_min_count);
        CHECK(details.min_count == test.min_count);

        CHECK(details.has_max_count);
        CHECK(details.max_count == test.max_count);

        CHECK(details.has_used_count);
        CHECK(details.used_count == test.used_count);

        CHECK(details.option_list == option_list);
        CHECK(std::string(error.what()) == test.message);
        CHECK(error.get_exit_code() == static_cast<int>(CLI::ExitCodes::RequiredError));
    }
}

TEST_CASE_METHOD(TApp, "Issue984: real RequiredError preserves context", "[issue984]") {
    using Required = CLI::RequiredError;

    Required::Reason expected_reason = Required::Reason::Unknown;
    std::string expected_name;

    std::size_t expected_min = 0;
    std::size_t expected_max = 0;
    std::size_t expected_used = 0;

    args = {};

    SECTION("Missing required option") {
        app.add_flag("--input")->required();

        expected_reason = Required::Reason::MissingOption;
        expected_name = "--input";
    }

    SECTION("Missing required subcommand") {
        app.add_subcommand("run")->required();

        expected_reason = Required::Reason::MissingSubcommand;
        expected_name = "run";
    }

    SECTION("Missing required option group") {
        auto *group = app.add_option_group("settings");
        group->add_flag("--fast");
        group->required();

        expected_reason = Required::Reason::MissingOptionGroup;
        expected_name = "[Option Group: settings]";
    }

    SECTION("Too few subcommands") {
        app.add_subcommand("first");
        app.add_subcommand("second");
        app.require_subcommand(2);

        args = {"first"};

        expected_reason = Required::Reason::SubcommandCount;
        expected_min = 2;
        expected_used = 1;
    }

    SECTION("Too few options") {
        app.add_flag("--first");
        app.add_flag("--second");
        app.require_option(2, 0);

        args = {"--first"};

        expected_reason = Required::Reason::OptionCount;
        expected_min = 2;
        expected_used = 1;
    }

    SECTION("Too many options") {
        app.add_flag("--first");
        app.add_flag("--second");
        app.require_option(0, 1);

        args = {"--first", "--second"};

        expected_reason = Required::Reason::OptionCount;
        expected_max = 1;
        expected_used = 2;
    }

    try {
        run();
        FAIL("Expected a RequiredError");
    } catch(const CLI::RequiredError &error) {
        const auto &details = error.get_details();

        CHECK(details.reason == expected_reason);
        CHECK(details.item_name == expected_name);

        if(expected_reason == Required::Reason::SubcommandCount || expected_reason == Required::Reason::OptionCount) {

            CHECK(details.has_min_count);
            CHECK(details.min_count == expected_min);

            CHECK(details.has_used_count);
            CHECK(details.used_count == expected_used);

        } else {
            CHECK_FALSE(details.has_min_count);
            CHECK_FALSE(details.has_used_count);
        }

        if(expected_reason == Required::Reason::OptionCount) {
            CHECK(details.has_max_count);
            CHECK(details.max_count == expected_max);

            CHECK(details.option_list.find("--first") != std::string::npos);
            CHECK(details.option_list.find("--second") != std::string::npos);
        } else {
            CHECK_FALSE(details.has_max_count);
        }

        CHECK(error.get_exit_code() == static_cast<int>(CLI::ExitCodes::RequiredError));
    }
}

TEST_CASE("Issue984: failure_message customizes real RequiredError", "[issue984]") {
    CLI::App app{"Issue984 required integration test"};

    app.add_flag("--first");
    app.add_flag("--second");
    app.require_option(2, 0);

    bool formatter_called = false;
    const CLI::RequiredError *caught_error = nullptr;
    app.failure_message([&formatter_called, &caught_error](const CLI::App *current_app, const CLI::Error &error) {
        formatter_called = true;
        const auto *required = (caught_error == &error) ? caught_error : nullptr;

        if(required != nullptr) {
            const auto &details = required->get_details();

            if(details.reason == CLI::RequiredError::Reason::OptionCount && details.has_min_count &&
               details.has_used_count && details.used_count < details.min_count) {

                return std::string("Please select at least ") + std::to_string(details.min_count) +
                       " options. You selected only " + std::to_string(details.used_count) + ".\n";
            }
        }

        return CLI::FailureMessage::simple(current_app, error);
    });

    try {
        const char *argv[] = {"issue984-required-demo", "--first"};
        app.parse(2, argv);
        FAIL("Expected a CLI::RequiredError exception");
    } catch(const CLI::RequiredError &error) {
        caught_error = &error;
        std::ostringstream out;
        std::ostringstream err;

        const int exit_code = app.exit(error, out, err);
        caught_error = nullptr;

        CHECK(formatter_called);

        CHECK(exit_code == static_cast<int>(CLI::ExitCodes::RequiredError));

        CHECK(out.str().empty());

        CHECK(err.str() == "Please select at least 2 options. You selected only 1.\n");
    }
}
