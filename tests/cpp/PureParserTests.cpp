#include "../../cpp_src/PureParser.hpp"
#include <iostream>
#include <vector>
#include <functional>

namespace {

int failures = 0;

void expect_true(bool condition, const char *name) {
    if (!condition) {
        std::cerr << "[Failed] " << name << std::endl;
        failures++;
    }
}

void expect_eq(const std::string &actual, const std::string &expected, const char *name) {
    if (actual != expected) {
        std::cerr << "[Failed] " << name << std::endl;
        std::cerr << "  expected: \"" << expected << "\"" << std::endl;
        std::cerr << "  actual:   \"" << actual << "\"" << std::endl;
        failures++;
    }
}

void expect_status(PureParserStatus actual, PureParserStatus expected, const char *name) {
    if (actual != expected) {
        std::cerr << "[Failed] " << name << std::endl;
        failures++;
    }
}

struct Scenario {
    const char *name;
    std::function<void()> run;
};

void run_regression_suite() {
    {
        PureParser parser;
        expect_eq(parser.execute("Hello world", true, true), "Hello world", "regression_plain");
    }
    {
        PureParser parser;
        parser.assignVariable("name", "Stan");
        expect_eq(parser.execute("Hello, &name", true, true), "Hello, Stan", "regression_variable");
    }
    {
        PureParser parser;
        parser.assignVariable("name", "Stan");
        parser.assignVariable("anotherName", "Paul");
        expect_eq(
            parser.execute("Please wait, &name: we're calling &[&anotherName ## another guy]", true, true),
            "Please wait, Stan: we're calling Paul",
            "regression_block_with_variable");
    }
    {
        PureParser parser;
        parser.assignVariable("name", "Stan");
        expect_eq(
            parser.execute("Please wait, &name: we're calling &[&anotherName ## another guy]", true, true),
            "Please wait, Stan: we're calling another guy",
            "regression_block_with_plain");
    }
    {
        PureParser parser;
        parser.assignVariable("folder", "Documents");
        expect_eq(
            parser.execute("Congrats! You saved it &[in folder '&folder'].", true, true),
            "Congrats! You saved it in folder 'Documents'.",
            "regression_block_rich");
    }
    {
        PureParser parser;
        expect_eq(
            parser.execute("Congrats! You saved it &[in folder '&folder'].", true, true),
            "Congrats! You saved it.",
            "regression_inactive_block");
    }
    {
        PureParser parser;
        const std::string formula = "&[Agent &creatorName ## You] changed reminder &[«&comment»] &[:target: for &[&targetName ## you]] on &date at &time";
        parser.assignVariable("comment", "Check his payment");
        parser.assignVariable("date", "today");
        parser.assignVariable("time", "11:30 AM");
        parser.enableAlias("target");
        expect_eq(
            parser.execute(formula, true, true),
            "You changed reminder «Check his payment» for you on today at 11:30 AM",
            "regression_complex_active_alias");
    }
    {
        PureParser parser;
        const std::string formula = "&[Agent &creatorName ## You] changed reminder &[«&comment»] &[:target: for &[&targetName ## you]] on &date at &time";
        parser.assignVariable("comment", "Check his payment");
        parser.assignVariable("date", "today");
        parser.assignVariable("time", "11:30 AM");
        expect_eq(
            parser.execute(formula, true, true),
            "You changed reminder «Check his payment» on today at 11:30 AM",
            "regression_complex_inactive_alias");
    }
}

void run_edge_cases() {
    {
        PureParser parser;
        expect_eq(parser.execute("&[a &[b ## c] ## d]", true, true), "a b", "nesting_blocks");
    }
    {
        PureParser parser;
        parser.assignVariable("level", "5");
        std::string formula = "&[l1 ## &[l2 ## &[l3 ## &[l4 ## &[l5 ## &level]]]]]";
        expect_eq(parser.execute(formula, true, true), "l1", "deep_nesting");
    }
    {
        PureParser parser;
        parser.enableAlias("one");
        expect_eq(parser.execute("&[:one: one coupon]", true, true), "one coupon", "alias_one");
    }
    {
        PureParser parser;
        expect_eq(parser.execute("You have &[:none: no coupons ## :one: one coupon ## &number coupons]", true, true), "You have", "inactive_aliases");
    }
    {
        PureParser parser;
        const std::string formula = "You have &[:none: no coupons ## :one: one coupon ## &number coupons]";
        parser.enableAlias("one");
        expect_eq(parser.execute(formula, true, true), "You have one coupon", "readme_alias_one");
    }
    {
        PureParser parser;
        const std::string formula = "You have &[:none: no coupons ## :one: one coupon ## &number coupons]";
        parser.assignVariable("number", "12");
        expect_eq(parser.execute(formula, true, true), "You have 12 coupons", "readme_variable_number");
    }
    {
        PureParser parser;
        parser.assignVariable("number", "12");
        expect_eq(parser.execute("You have &number coupons", true, true), "You have 12 coupons", "variable_plural");
    }
    {
        PureParser parser;
        parser.assignVariable("name", "");
        expect_eq(parser.execute("Hello, &name!", true, true), "Hello,!", "empty_variable_value");
    }
    {
        PureParser parser;
        parser.assignVariable("greeting", "Привет");
        expect_eq(parser.execute("&greeting, world", true, true), "Привет, world", "unicode_value");
    }
    {
        PureParser parser;
        expect_eq(parser.execute("A & B", true, true), "A & B", "literal_ampersand_without_name");
        expect_eq(parser.execute("$name @name", true, true), "$name @name", "legacy_prefixes_are_literal_by_default");
    }
    {
        PureParser parser;
        expect_eq(parser.execute("  padded  text  ", false, true), "  padded  text  ", "collapse_spaces_off");
    }
    {
        PureParser parser;
        expect_eq(parser.execute("  padded  text  ", true, true), "padded text", "collapse_spaces_on");
    }
    {
        PureParser parser;
        expect_eq(parser.execute("word  .", true, true), "word.", "collapse_before_punctuation");
    }
    {
        PureParser parser;
        PureParserConfig config;
        config.element_token = "@";
        config.block_opener_token = "{";
        config.block_closer_token = "}";
        config.separator_token = "|";
        config.alias_token = "~";
        PureParser custom(config);
        custom.assignVariable("name", "Ada");
        expect_eq(custom.execute("Hello @name @[{formal: Ms. @name ## @name}]", true, true), "Hello Ada @[{formal: Ms. Ada ## Ada}]", "custom_tokens");
    }
    {
        PureParser parser;
        parser.assignVariable("folder", "Family");
        expect_eq(
            parser.execute("Saved into &[folder '&folder' ## default folder].", true, true),
            "Saved into folder 'Family'.",
            "block_first_valid_frame");
    }
    {
        PureParser parser;
        expect_eq(
            parser.execute("Saved into &[folder '&folder' ## default folder].", true, true),
            "Saved into default folder.",
            "block_fallback_frame");
    }
    {
        PureParser parser;
        expect_eq(parser.execute("&[broken", true, true), "&[broken", "malformed_unclosed_block");
    }
    {
        PureParser parser;
        expect_eq(parser.execute("&&name", true, true), "", "ampersand_without_variable");
    }
    {
        PureParser parser;
        parser.assignVariable("a", "1");
        parser.assignVariable("b", "2");
        expect_eq(parser.execute("&a and &b", true, true), "1 and 2", "multiple_variables");
    }
    {
        PureParser parser;
        parser.assignVariable("a", "1");
        parser.discardVariable("a");
        expect_eq(parser.execute("&[fallback ## &a]", true, true), "fallback", "discarded_variable");
    }
    {
        PureParser parser;
        parser.enableAlias("x");
        parser.disableAlias("x");
        expect_eq(parser.execute("&[:x: yes ## no]", true, true), "no", "discarded_alias");
    }
    {
        PureParser parser;
        parser.assignVariable("value", "ok");
        const PureResult result = parser.executeEx("&value", true, false);
        expect_status(result.status, PureParserStatus::Success, "execute_ex_success");
        expect_eq(result.output, "ok", "execute_ex_output");
        expect_true(result.error_offset == 0, "execute_ex_offset");
    }
    {
        PureParser parser;
        const PureResult result = parser.executeEx("&name", true, true);
        expect_status(result.status, PureParserStatus::ResolveError, "execute_ex_resolve_error");
        expect_eq(result.output, "", "execute_ex_resolve_error_output");
        expect_true(result.error_offset == 1, "execute_ex_resolve_error_offset");
    }
    {
        PureParser parser;
        const PureResult result = parser.executeEx("Hello &name", true, true);
        expect_status(result.status, PureParserStatus::ResolveError, "resolve_error_offset_midway");
        expect_true(result.error_offset == 7, "resolve_error_offset_midway_value");
    }
    {
        PureParser parser;
        const PureResult result = parser.executeEx("ok &[unterminated", false, true);
        expect_status(result.status, PureParserStatus::Success, "partial_success_unclosed_block");
        expect_eq(result.output, "ok &[unterminated", "partial_success_output");
        expect_true(result.error_offset == 0, "partial_success_offset");
    }
    {
        PureParser parser;
        PureParserConfig config;
        config.escape_token = "\\";
        PureParser escaped(config);
        expect_eq(escaped.execute("Research \\& development", true, true), "Research & development", "escape_ampersand");
    }
    {
        PureParser parser;
        PureParserConfig config;
        config.escape_token = "\\";
        PureParser escaped(config);
        expect_eq(escaped.execute("Open \\[closed", true, true), "Open [closed", "escape_bracket");
    }
    {
        PureParser parser;
        PureParserConfig config;
        config.escape_token = "\\";
        PureParser escaped(config);
        expect_eq(escaped.execute("&[literal \\] inside ## fallback]", true, true), "literal ] inside", "escape_closer_inside_block");
    }
    {
        PureParser parser;
        PureParserConfig config;
        config.escape_token = "\\";
        PureParser escaped(config);
        expect_eq(escaped.execute("&[a \\[ b ## fallback]", true, true), "a [ b", "escape_opener_inside_block");
    }
    {
        PureParser parser;
        PureParserConfig config;
        config.escape_token = "\\";
        PureParser escaped(config);
        escaped.assignVariable("name", "Ann");
        expect_eq(escaped.execute("Hello &name", true, true), "Hello Ann", "escape_disabled_by_default_behavior");
    }
    {
        PureParser parser;
        expect_eq(parser.execute("", true, true), "", "empty_formula");
    }
    {
        PureParser parser;
        parser.assignVariable("x", "1");
        parser.execute("value=&x", true, true);
        parser.assignVariable("x", "2");
        expect_eq(parser.execute("value=&x", true, false), "value=2", "reset_on_finish_false");
        parser.reset();
        expect_eq(parser.execute("&[fallback ## &x]", true, true), "fallback", "manual_reset");
    }
    {
        PureParser parser;
        parser.assignVariable("x", "1");
        const PureResult failed = parser.executeEx("&missing", true, true);
        expect_status(failed.status, PureParserStatus::ResolveError, "reset_after_resolve_error");
        const PureResult after_reset = parser.executeEx("&x", true, false);
        expect_status(after_reset.status, PureParserStatus::ResolveError, "reset_after_resolve_error_clears_state");
    }
    {
        PureParser parser;
        parser.assignVariable("x", "1");
        parser.executeEx("ok &[unterminated", false, true);
        const PureResult after_reset = parser.executeEx("&x", true, false);
        expect_status(after_reset.status, PureParserStatus::ResolveError, "reset_after_partial_success");
    }
    {
        PureParser parser;
        const PureResult result = parser.executeEx("ok &[&[unclosed", false, true);
        expect_status(result.status, PureParserStatus::Success, "nested_block_partial_success");
        expect_true(result.error_offset == 0, "nested_block_partial_offset");
    }
    {
        PureParser parser;
        expect_eq(parser.execute("&1name", true, true), "&1name", "digit_first_not_variable");
        parser.assignVariable("name1", "Ada");
        expect_eq(parser.execute("&name1", true, true), "Ada", "digit_in_variable_name");
    }
    {
        PureParser parser;
        PureParserConfig config;
        config.escape_token = "\\";
        PureParser escaped(config);
        expect_eq(escaped.execute("path \\alpha", true, true), "path \\alpha", "escape_ignores_non_dsl");
    }
    {
        PureParser parser;
        PureParserConfig config;
        config.escape_token = "\\";
        PureParser escaped(config);
        expect_eq(escaped.execute("sep \\## here", true, true), "sep ## here", "escape_separator");
    }
}

} // namespace

int main() {
    run_regression_suite();
    run_edge_cases();

    if (failures == 0) {
        std::cout << "== All C++ tests passed OK ==" << std::endl;
        return 0;
    }

    std::cerr << "== " << failures << " C++ test(s) failed ==" << std::endl;
    return 1;
}
