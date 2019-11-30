//
// Created by Stan Potemkin on 30.11.2019.
//

#include "PureParser.h"
#include <iostream>

static void runPlainCheck() {
    PureParser parser;
    std::cout << "-- Plain check --" << std::endl;
    std::cout << parser.parse("Hello world", true) << std::endl;
    std::cout << std::endl;
}

static void runVariableCheck() {
    PureParser parser;
    parser.assignVariable("name", "Stan");

    std::cout << "-- Variable check --" << std::endl;
    std::cout << parser.parse("Hello, $name", true) << std::endl;
    std::cout << std::endl;
}

static void runVariableAndBlockvarCheck() {
    PureParser parser;
    parser.assignVariable("name", "Stan");
    parser.assignVariable("anotherName", "Paul");

    std::cout << "-- Variable and block-with-variable check --" << std::endl;
    std::cout << parser.parse("Please wait, $name: we're calling $[$anotherName ## another guy]", true) << std::endl;
    std::cout << std::endl;
}

static void runVariableAndBlockplainCheck() {
    PureParser parser;
    parser.assignVariable("name", "Stan");

    std::cout << "-- Variable and block-with-plain check --" << std::endl;
    std::cout << parser.parse("Please wait, $name: we're calling $[$anotherName ## another guy]", true) << std::endl;
    std::cout << std::endl;
}

static void runBlockrichCheck() {
    PureParser parser;
    parser.assignVariable("folder", "Documents");

    std::cout << "-- Block-with-rich check --" << std::endl;
    std::cout << parser.parse("Congrats! You saved it $[in folder '$folder'].", true) << std::endl;
    std::cout << std::endl;
}

static void runBlocknoneCheck() {
    PureParser parser;

    std::cout << "-- Block-none check --" << std::endl;
    std::cout << parser.parse("Congrats! You saved it $[in folder '$folder'].", true) << std::endl;
    std::cout << std::endl;
}

static void runComplexCheck() {
    PureParser parser;
    parser.assignVariable("comment","Check his payment");
    parser.enableAlias("target");
    parser.assignVariable("date", "today");
    parser.assignVariable("time", "11:30 AM");

    std::cout << "-- Complex check --" << std::endl;
    std::cout << parser.parse("$[Agent $creatorName ## You] changed reminder $[«$comment»] $[:target: for $[$targetName ## you]] on $date at $time", true) << std::endl;
    std::cout << std::endl;
}

int main() {
    runPlainCheck();
    runVariableCheck();
    runVariableAndBlockvarCheck();
    runVariableAndBlockplainCheck();
    runBlockrichCheck();
    runBlocknoneCheck();
    runComplexCheck();
    return 0;
}
