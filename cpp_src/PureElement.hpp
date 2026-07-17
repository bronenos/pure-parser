//
//  PureElement.hpp
//  PureParser
//
//  Copyright © 2019-2026 bronenos All rights reserved.
//  <For detailed info about how this parser works, please refer to README.md file>
//

#ifndef PureElement_hpp
#define PureElement_hpp

#include <string>
#include <list>
#include <utility>
#include <cstddef>

enum PureElementType {
    /// `payload` is the alias name;
    /// `children` are the frame's elements
    PureElementTypeFrame,
    
    /// `payload` is empty;
    /// `children` are the block's elements
    PureElementTypeBlock,
    
    /// `payload` is the variable name;
    /// `children` are empty
    PureElementTypeVariable,
    
    /// `payload` is the textual content;
    /// `children` are empty
    PureElementTypeSlice
};

struct PureElement {
    PureElementType type;
    std::string payload;
    std::list<PureElement> children;

    /// Absolute offset of this element within the original formula.
    /// Used for best-effort resolve-error diagnostics.
    size_t offset;

    PureElement(
        PureElementType type,
        std::string payload = std::string(),
        std::list<PureElement> children = {},
        size_t offset = 0
    )
    : type(type)
    , payload(std::move(payload))
    , children(std::move(children))
    , offset(offset) {}

    PureElement(const PureElement &other) = default;
    PureElement(PureElement &&other) noexcept = default;
    PureElement &operator=(const PureElement &other) = default;
    PureElement &operator=(PureElement &&other) noexcept = default;
};

#endif /* PureElement_hpp */
