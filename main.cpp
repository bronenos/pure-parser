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

static void runVariableAndBlockCheck() {
    PureParser parser;
    parser.assignVariable("name", "Stan");
    parser.assignVariable("anotherName", "Paul");

    std::cout << "-- Variable and block check --" << std::endl;
    std::cout << parser.parse("Please wait, $name. We're calling $[$anotherName ## another guy]", true) << std::endl;
    std::cout << std::endl;
}

int main() {
    runPlainCheck();
    runVariableCheck();
    runVariableAndBlockCheck();
    return 0;
}
