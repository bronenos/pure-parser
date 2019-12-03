//
// Created by Stan Potemkin on 30.11.2019.
//

#include "PureParser.hpp"
#include <string>
#include <map>
#include <set>
#include <iostream>

struct PureCheckItem {
    std::string name;
    std::string formula;
    std::map<std::string, std::string> variables;
    std::set<std::string> aliases;
    std::string result;

    ~PureCheckItem() {
        PureParser parser;
        std::cout << "-- " << name << " --" << std::endl;

        for (auto &variable : variables) {
            parser.assignVariable(variable.first, variable.second);
            std::cout << "Variable[" << variable.first << "] = " << variable.second << std::endl;
        }

        for (auto &alias : aliases) {
            parser.enableAlias(alias);
            std::cout << "Alias[" << alias << "]" << std::endl;
        }

        const std::string parsed = parser.perform(formula, true, true);
        std::cout << "Parsed: " << parsed << std::endl;

        if (parsed == result) {
            std::cout << "[OK]" << std::endl;
        }
        else {
            std::cout << "Must be: " << result << std::endl;
            std::cout << "[FAILED]" << std::endl;
        }

        std::cout << std::endl;
    };
};

int main() {
    PureCheckItem {
            .name = "Plain check",
            .variables = {
            },
            .aliases = {
            },
            .formula = "Hello world",
            .result = "Hello world"
    };

    PureCheckItem {
            .name = "Variable check",
            .variables = {
                    {"name", "Stan"}
            },
            .aliases = {
            },
            .formula = "Hello, $name",
            .result = "Hello, Stan"
    };

    PureCheckItem {
            .name = "Variable and block-with-variable check",
            .variables = {
                    {"name", "Stan"},
                    {"anotherName", "Paul"},
            },
            .aliases = {
            },
            .formula = "Please wait, $name: we're calling $[$anotherName ## another guy]",
            .result = "Please wait, Stan: we're calling Paul"
    };

    PureCheckItem {
            .name = "Variable and block-with-plain check",
            .variables = {
                    {"name", "Stan"}
            },
            .aliases = {
            },
            .formula = "Please wait, $name: we're calling $[$anotherName ## another guy]",
            .result = "Please wait, Stan: we're calling another guy"
    };

    PureCheckItem {
            .name = "Block-with-rich check",
            .variables = {
                    {"folder", "Documents"}
            },
            .aliases = {
            },
            .formula = "Congrats! You saved it $[in folder '$folder'].",
            .result = "Congrats! You saved it in folder 'Documents'."
    };

    PureCheckItem {
            .name = "Block-none check",
            .variables = {
            },
            .aliases = {
            },
            .formula = "Congrats! You saved it $[in folder '$folder'].",
            .result = "Congrats! You saved it."
    };

    PureCheckItem {
            .name = "Complex check",
            .variables = {
                    {"comment", "Check his payment"},
                    {"date", "today"},
                    {"time", "11:30 AM"}
            },
            .aliases = {
                    "target"
            },
            .formula = "$[Agent $creatorName ## You] changed reminder $[«$comment»] $[:target: for $[$targetName ## you]] on $date at $time",
            .result = "You changed reminder «Check his payment» for you on today at 11:30 AM"
    };

    return 0;
}
