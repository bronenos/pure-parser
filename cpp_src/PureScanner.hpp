//
//  PureScanner.hpp
//  PureParser
//
//  Copyright © 2019-2026 bronenos All rights reserved.
//  <For detailed info about how this parser works, please refer to README.md file>
//

#ifndef PureScanner_hpp
#define PureScanner_hpp

#include <string>

/**
 * Scanner utility for detecting DSL tokens inside an input
 * and extracting content between keyword tokens.
 */
class PureScanner {
public:
    /**
     * Create a scanner over the given input.
     * @param input text to scan
     * @param escape_token escape prefix; empty disables escaping
     */
    explicit PureScanner(std::string input, std::string escape_token = std::string());

    /**
     * Reconfigure the scanner for a new input and optional captured prefix slice.
     * @param input new text to scan
     * @param last_slice slice captured before the current input
     */
    void reset(std::string input, std::string last_slice = std::string());

    /**
     * Rebind the scanner to nested block content and reset local position accounting.
     */
    void resetInnerContent(std::string inner);

    /** Configure the escape prefix used by escape-aware scanning. */
    void setEscapeToken(std::string escape_token);

    /**
     * @return whether the scanner still has unread input
     */
    bool canContinue() const;

    /**
     * If `needle` is at the cursor, split the input:
     * text before the needle goes to `last_slice`, text after it becomes the new input.
     * @return whether the needle matched at the cursor
     */
    bool detectAndSlice(const std::string &needle);

    /**
     * Extract the balanced payload between `opener_token` and `closer_token`.
     * Escaped opener/closer tokens are ignored for depth counting.
     * @return whether a balanced region was found
     */
    bool detectAndExtract(const std::string &opener_token, const std::string &closer_token);
    
    /**
     * Test the current cursor character or suffix with a callback.
     */
    bool detectWithCallback(bool(*callback)(char));
    bool detectWithCallback(bool(*callback)(const std::string &));

    /**
     * Move the internal cursor forward without splitting the input.
     */
    void lookBy(size_t offset);

    /**
     * Advance the cursor by `offset` characters and split the input at the new position.
     */
    void skipBy(size_t offset);

    /**
     * Consume `escape` followed by `literal_token` and expose the literal token text in `last_slice`.
     */
    bool consumeEscapePlusToken(const std::string &escape, const std::string &literal_token);

    /** Absolute position of the cursor within the original top-level formula. */
    size_t position() const;

    /** Unread suffix starting at the cursor. */
    std::string remainingFromCursor() const;

    /** Whether the token at the cursor is preceded by an escape prefix. */
    bool isCurrentTokenEscaped() const;

    /** Whether the character at `index` is preceded by an escape prefix. */
    bool isEscapedAt(size_t index) const;

    /** Whether `needle` matches at the current cursor. */
    bool matchesAtCursor(const std::string &needle) const;

    /** Treat `token` as literal text and advance past the escape prefix plus token. */
    void consumeLiteralToken(const std::string &token);

public:
    /// The current input this scanner operates over
    std::string input;

    /// The slice captured by the most recent detecting operation
    std::string last_slice;

    /// The unread suffix after the most recent detecting operation
    std::string following_slice;

    /// Text before an escaped DSL token inside the current slice
    std::string pending_prefix;

private:
    std::string _escape_token;
    std::string::iterator _current_iter;

    /// Bytes consumed before the current `input` buffer (for absolute offsets)
    size_t _consumed_before_current_input;
};

#endif /* PureScanner_hpp */
