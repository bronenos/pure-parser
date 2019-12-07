//
//  PureParser.hpp
//  PureParser
//
//  Copyright © 2019 JivoSite. All rights reserved.
//  <For detailed info about how this parser works, please refer to README.md file>
//

#ifndef PureParser_hpp
#define PureParser_hpp

#include "PureElement.hpp"
#include <string>
#include <map>
#include <set>
#include <utility>
#include <optional>

/*
 Default tokens
*/
extern const char * const kPureParserDefaultElementToken; // "$"
extern const char * const kPureParserDefaultBlockOpenerToken; // "["
extern const char * const kPureParserDefaultBlockCloserToken; // "]"
extern const char * const kPureParserDefaultSeparatorToken; // "##"
extern const char * const kPureParserDefaultAliasToken; // ":"

/*
 Parser configuration with tokens to use when parsing formulas
*/
struct PureConfig {
    string element_token = kPureParserDefaultElementToken;
    string block_opener_token = kPureParserDefaultBlockOpenerToken;
    string block_closer_token = kPureParserDefaultBlockCloserToken;
    string separator_token = kPureParserDefaultSeparatorToken;
    string alias_token = kPureParserDefaultAliasToken;
};

/*
 The parser itself
*/
class PureParser {
public:
    PureParser(PureConfig config = {});

    /*
     Memory management:
     - reset all variables & aliases, any time between different usages
    */
    void reset();

    /*
     Variables management:
     - assign the variable with value
     - discard the variable
    */
    void assignVariable(std::string name, std::string value);
    void discardVariable(std::string name);

    /*
     Aliases management:
     - enable the alias
     - discard the alias
    */
    void enableAlias(std::string name);
    void disableAlias(std::string name);

    /*
     Performing:
     - calculates the formula with assigned variables and enabled aliases
    */
    std::string perform(std::string formula, bool collapse_spaces, bool reset_on_finish);

private:
    PureElement parseFrame(std::string source, size_t *scanned_len);
    std::optional<PureElement> parseElement(std::string source, size_t *scanned_len);
    std::optional<PureElement> parseBlockElement(std::string source, size_t *scanned_len);
    std::optional<PureElement> parseVariableElement(std::string source, size_t *scanned_len);
    std::string trim(const std::string string);

private:
    PureConfig _config;
    std::map<std::string, std::string> _assigned_variables;
    std::set<std::string> _enabled_aliases;
};

#endif /* PureParser_hpp */
