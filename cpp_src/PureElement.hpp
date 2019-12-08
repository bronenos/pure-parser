//
//  PureElement.hpp
//  PureParser
//
//  Copyright © 2019 JivoSite. All rights reserved.
//  <For detailed info about how this parser works, please refer to README.md file>
//

#ifndef PureElement_hpp
#define PureElement_hpp

#include <string>
#include <list>
#include <optional>
#include <variant>

enum PureElementType {
    PureElementTypeFrame,
    PureElementTypeBlock,
    PureElementTypeVariable,
    PureElementTypeSlice
};

struct PureElement {
    PureElementType type;
    std::string payload;
    std::list<PureElement> children;

    PureElement(PureElementType type, std::string payload = std::string(), std::list<PureElement> children = {}) {
        this->type = type;
        this->payload = payload;
        this->children = children;
    }

    PureElement(const PureElement &other) {
        this->type = other.type;
        this->payload = other.payload;
        this->children = other.children;
    }
};

#endif /* PureElement_hpp */
