//
// Created by Stan Potemkin on 30.11.2019.
//

#include "PureParser.h"
#include <iostream>

int main() {
    PureParser parser;
    std::cout << parser.parse("Hello World", true) << std::endl;

    return 0;
}
