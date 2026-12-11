//
//  PureParser.hpp
//  PureParser
//
//  Copyright © 2019-2026 bronenos All rights reserved.
//  <For detailed info about how this parser works, please refer to README.md file>
//

#ifndef PureParser_hpp
#define PureParser_hpp

#include "PureElement.hpp"
#include <string>
#include <map>
#include <set>
#include <optional>
#include <cstddef>
#include <cstdint>

class PureScanner;

/**
 * By default, the config
 * uses these tokens for scanning
*/
extern const char * const kPureParserDefaultElementToken; // "&"
extern const char * const kPureParserDefaultBlockOpenerToken; // "["
extern const char * const kPureParserDefaultBlockCloserToken; // "]"
extern const char * const kPureParserDefaultSeparatorToken; // "##"
extern const char * const kPureParserDefaultAliasToken; // ":"

/**
 * The parsing configuration that you can redefine
 * to get your own behavior of scanning process.
 * An empty escape_token disables escaping (default, backward compatible).
 */
struct PureParserConfig {
    std::string element_token = kPureParserDefaultElementToken;
    std::string block_opener_token = kPureParserDefaultBlockOpenerToken;
    std::string block_closer_token = kPureParserDefaultBlockCloserToken;
    std::string separator_token = kPureParserDefaultSeparatorToken;
    std::string alias_token = kPureParserDefaultAliasToken;
    std::string escape_token;
};

enum class PureParserStatus {
    Success,
    ParseError,
    ResolveError,
    InvalidInput
};

struct PureResult {
    PureParserStatus status = PureParserStatus::InvalidInput;
    std::string output;
    size_t error_offset = 0;
};

/**
 * The PureParser itself.
 * NOT thread-safe: use one instance per thread or external synchronization.
 */
class PureParser {
public:
    /**
     * Create the parser with a custom configuration,
     * or use the built-in one with the standard tokens listed above.
     */
    PureParser(PureParserConfig config = {});

    /**
     * Reset all variables and aliases assigned between executions.
     */
    void reset();

    /**
     * Variables management:
     * - assign a value to a variable
     * - discard a variable
     */
    void assignVariable(const std::string &name, const std::string &value);
    void discardVariable(const std::string &name);

    /**
     * Alias management:
     * - enable an alias
     * - discard an alias
     */
    void enableAlias(const std::string &name);
    void disableAlias(const std::string &name);

    /**
     * Execute the formula with previously assigned variables and aliases.
     * Returns only the output string.
     */
    std::string execute(const std::string &formula, bool collapse_spaces, bool reset_on_finish);

    /**
     * Execute the formula and return structured status, output, and error_offset.
     */
    PureResult executeEx(const std::string &formula, bool collapse_spaces, bool reset_on_finish);

private:
    /** Parse the formula as a root frame, resolve it, and build a PureResult. */
    PureResult executeInternal(const std::string &formula, bool collapse_spaces, bool reset_on_finish);

    std::optional<PureElement> recognizeFrame(const std::string &input, size_t *scanned_len, size_t base_offset);
    std::optional<PureElement> recognizeElement(const std::string &input, size_t *scanned_len, size_t base_offset);
    std::optional<PureElement> recognizeBlockElement(const std::string &input, size_t *scanned_len, size_t base_offset);
    std::optional<PureElement> recognizeVariableElement(const std::string &input, size_t *scanned_len, size_t base_offset);

    std::optional<std::string> resolveFrame(const PureElement &frame, std::uint8_t depth);
    std::optional<std::string> resolveSlice(const PureElement &slice);
    std::optional<std::string> resolveElement(const PureElement &element, std::uint8_t depth);
    std::optional<std::string> resolveBlockElement(const PureElement &block, std::uint8_t depth);
    std::optional<std::string> resolveVariableElement(const PureElement &variable);

    std::string removeExtraSpaces(const std::string &string);

    /** When escaping is enabled, consume an escape sequence and emit a literal DSL token slice. */
    bool consumeEscapeIfNeeded(PureScanner &scanner);

    /** Find the best-effort source offset for a ResolveError in the given frame. */
    size_t locateResolveError(const PureElement &frame) const;

private:
    PureParserConfig _config;
    std::map<std::string, std::string> _assigned_variables;
    std::set<std::string> _enabled_aliases;
};

#endif /* PureParser_hpp */
