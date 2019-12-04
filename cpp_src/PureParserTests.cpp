//
// Created by Stan Potemkin on 30.11.2019.
//

#include "PureParser.hpp"
#include <string>
#include <map>
#include <set>
#include <vector>
#include <iostream>

typedef std::string test_formula_t;
typedef std::string test_output_t;
typedef std::string test_reference_t;
typedef std::pair<test_formula_t, std::optional<std::pair<test_output_t, test_reference_t>>> test_result_t;
typedef test_result_t(*test_func_t)(void);

static inline test_result_t result(test_formula_t formula, test_output_t output, test_reference_t reference) {
    if (output == reference) {
        return std::make_pair(formula, std::nullopt);
    }
    else {
        return std::make_pair(formula, std::make_pair(output, reference));
    }
}

static test_result_t test_Plain() {
    PureParser parser;
    const std::string formula = "Hello world";

    const std::string output = parser.perform(formula, true, true);
    const std::string reference = "Hello world";
    return result(formula, output, reference);
}

static test_result_t test_Variable() {
    PureParser parser;
    const std::string formula = "Hello, $name";
    
    parser.assignVariable("name", "Stan");

    const std::string output = parser.perform(formula, true, true);
    const std::string reference = "Hello, Stan";
    return result(formula, output, reference);
}

static test_result_t test_VariableAndBlockWithVariable() {
    PureParser parser;
    const std::string formula = "Please wait, $name: we're calling $[$anotherName ## another guy]";
    
    parser.assignVariable("name", "Stan");
    parser.assignVariable("anotherName", "Paul");
    
    const std::string output = parser.perform(formula, true, true);
    const std::string reference = "Please wait, Stan: we're calling Paul";
    return result(formula, output, reference);
}

static test_result_t test_VariableAndBlockWithPlain() {
    PureParser parser;
    const std::string formula = "Please wait, $name: we're calling $[$anotherName ## another guy]";
    
    parser.assignVariable("name", "Stan");
    
    const std::string output = parser.perform(formula, true, true);
    const std::string reference = "Please wait, Stan: we're calling another guy";
    return result(formula, output, reference);
}

static test_result_t test_BlockWithRich() {
    PureParser parser;
    const std::string formula = "Congrats! You saved it $[in folder '$folder'].";
    
    parser.assignVariable("folder", "Documents");
    
    const std::string output = parser.perform(formula, true, true);
    const std::string reference = "Congrats! You saved it in folder 'Documents'.";
    return result(formula, output, reference);
}

static test_result_t test_InactiveBlock() {
    PureParser parser;
    const std::string formula = "Congrats! You saved it $[in folder '$folder'].";
    
    const std::string output = parser.perform(formula, true, true);
    const std::string reference = "Congrats! You saved it.";
    return result(formula, output, reference);
}
    
static test_result_t test_Complex() {
    PureParser parser;
    const std::string formula = "$[Agent $creatorName ## You] changed reminder $[«$comment»] $[:target: for $[$targetName ## you]] on $date at $time";
    
    parser.assignVariable("comment", "Check his payment");
    parser.assignVariable("date", "today");
    parser.assignVariable("time", "11:30 AM");
    parser.enableAlias("target");

    const std::string output = parser.perform(formula, true, true);
    const std::string reference = "You changed reminder «Check his payment» for you on today at 11:30 AM";
    return result(formula, output, reference);
}

int main() {
    #define declare_test_case(func) std::make_pair((#func),(func))
    const std::vector<std::pair<std::string, test_func_t>> all_tests {
        declare_test_case(test_Plain),
        declare_test_case(test_Variable),
        declare_test_case(test_VariableAndBlockWithVariable),
        declare_test_case(test_VariableAndBlockWithPlain),
        declare_test_case(test_BlockWithRich),
        declare_test_case(test_InactiveBlock),
        declare_test_case(test_Complex)
    };
    #undef declare_test_case

    for (auto &test : all_tests) {
        const test_result_t result = test.second();
        std::cout << "Testing '" << test.first <<  "'" << std::endl;
        std::cout << "> Formula: " << result.first << std::endl;

        if (result.second.has_value()) {
            std::cout << "> Output: " << result.second->first << std::endl;
            std::cout << "> Reference: " << result.second->second << std::endl;
            std::cout << "[Failed]" << std::endl;
            return 1;
        }
        else {
            std::cout << "[OK]" << std::endl;
        }
        
        std::cout << std::endl;
    }

    std::cout << "== All test cases passed OK ==" << std::endl;
    return 0;
}
