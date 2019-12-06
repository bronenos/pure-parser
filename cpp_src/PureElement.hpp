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
#include <vector>
#include <optional>
#include <variant>

struct PureElement;
typedef std::variant<std::vector<PureElement>, std::string> pure_payload_t;

enum PureElementType {
    PureElementTypeFrame,
    PureElementTypeBlock,
    PureElementTypeVariable,
    PureElementTypeSlice
};

struct PureElement {
    PureElementType type;
    pure_payload_t payload;

    PureElement(PureElementType type, pure_payload_t payload) {
        this->type = type;
        this->payload = payload;
    }
};

#endif /* PureElement_hpp */
