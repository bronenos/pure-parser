//
//  PureParser.hpp
//  PureParser
//
//  Copyright © 2019 JivoSite. All rights reserved.
//  <For detailed info about how this parser works, please refer to README.md file>
//

#ifndef PureParser_hpp
#define PureParser_hpp

#include "pure_parser.h"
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
    std::string element_token;
    std::string block_opener_token;
    std::string block_closer_token;
    std::string separator_token;
    std::string alias_token;
    
    PureConfig()
    : element_token(kPureParserDefaultElementToken)
    , block_opener_token(kPureParserDefaultBlockOpenerToken)
    , block_closer_token(kPureParserDefaultBlockCloserToken)
    , separator_token(kPureParserDefaultSeparatorToken)
    , alias_token(kPureParserDefaultAliasToken) {
    }
    
    PureConfig(const pure_config_t &config)
    : element_token(config.element_token)
    , block_opener_token(config.block_opener_token)
    , block_closer_token(config.block_closer_token)
    , separator_token(config.separator_token)
    , alias_token(config.alias_token) {
    }
};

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
    PureElement parseFrame(std::string source) const;
    PureElement parseElement(std::string source) const;
    PureElement parseBlockElement(std::string source) const;
    PureElement parseVariableElement(std::string source) const;

    std::string substringInRange(std::string string, size_t since_index, size_t till_index) const;
    size_t findSeparator(std::string string) const;
    std::string trim(std::string string) const;

private:
    PureConfig _config;
    std::map<std::string, std::string> _assigned_variables;
    std::set<std::string> _enabled_aliases;
};

#endif /* PureParser_hpp */
