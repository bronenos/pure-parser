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
#include <optional>

enum PureElementType {
    PureElementTypeFrame,
    PureElementTypeBlock,
    PureElementTypeVariable,
    PureElementTypeUnknown
};

struct PureElement {
    PureElementType type;
    size_t length;
    std::optional<std::string> replacement;

    PureElement(PureElementType type, size_t length, std::optional<std::string> replacement)
    : type(type)
    , length(length)
    , replacement(replacement) {
    }

    PureElement withLengthEnlargedBy(size_t len) const {
        return PureElement(type, length + len, replacement);
    }
};

#endif /* PureElement_hpp */
