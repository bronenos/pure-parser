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

struct PureElement;
typedef std::variant<std::list<PureElement>, std::string> pure_payload_t;

enum PureElementType {
    PureElementTypeFrame,
    PureElementTypeBlock,
    PureElementTypeVariable,
    PureElementTypeSlice
};

struct PureElement {
    PureElementType type;
    pure_payload_t payload;

    PureElement() {
        this->type = PureElementTypeSlice;
        this->payload = pure_payload_t(std::string());
    }

    PureElement(const PureElement &other) {
        this->type = other.type;
        this->payload = other.payload;
    }

    PureElement(PureElementType type, std::list<PureElement> elements) {
        this->type = type;
        this->payload = pure_payload_t(elements);
    }

    PureElement(PureElementType type, std::string slice) {
        this->type = type;
        this->payload = pure_payload_t(slice);
    }
};

#endif /* PureElement_hpp */
