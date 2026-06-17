//
//  PureParser.swift
//  PureParser
//
//  Copyright © 2019 bronenos All rights reserved.
//  <For detailed info about how this parser works, please refer to README.md file>
//

import Foundation

#if canImport(PureParserC)
import PureParserC
#endif

public enum PureParserStatus {
    case success
    case parseError
    case resolveError
    case invalidInput
}

public struct PureParserResult {
    public let status: PureParserStatus
    public let output: String
    public let errorOffset: Int?
}

public protocol IPureParser: AnyObject {
    func assign(variable name: String, value: String?)
    func activate(alias: String, _ rule: Bool)
    func execute(_ formula: String, collapseSpaces: Bool, resetOnFinish: Bool) -> String
    func executeEx(_ formula: String, collapseSpaces: Bool, resetOnFinish: Bool) -> PureParserResult
}

@objc(PureParser) public final class PureParser: NSObject, IPureParser {
    private var config = pure_parser_config_t()
    private var parser = pure_parser_t()
    
    public override init() {
        super.init()
        pure_config_set_default(&config)
        pure_parser_init(&parser, &config)
    }
    
    deinit {
        pure_parser_destroy(&parser)
    }
    
    @objc(assignVariable:value:) public func assign(variable name: String, value: String?) {
        if let value = value {
            pure_parser_assign_var(&parser, name, value)
        }
        else {
            pure_parser_discard_var(&parser, name)
        }
    }
    
    @objc(activateAlias:rule:) public func activate(alias: String, _ rule: Bool) {
        if rule {
            pure_parser_enable_alias(&parser, alias)
        }
        else {
            pure_parser_discard_alias(&parser, alias)
        }
    }
    
    @objc(execute:collapseSpaces:resetOnFinish:) public func execute(_ formula: String, collapseSpaces: Bool, resetOnFinish: Bool) -> String {
        executeEx(formula, collapseSpaces: collapseSpaces, resetOnFinish: resetOnFinish).output
    }

    public func executeEx(_ formula: String, collapseSpaces: Bool, resetOnFinish: Bool) -> PureParserResult {
        var result = pure_result_t()
        pure_parser_execute_ex(&parser, formula, collapseSpaces, resetOnFinish, &result)
        defer { pure_result_free(&result) }

        let output: String
        if let buffer = result.output, result.output_len > 0 {
            output = String(bytesNoCopy: buffer, length: Int(result.output_len), encoding: .utf8, freeWhenDone: false) ?? String()
        }
        else {
            output = String()
        }

        let status = PureParserStatus(cStatus: result.status)
        let hasOffset = status == .parseError || status == .resolveError
        let errorOffset = hasOffset ? Int(result.error_offset) : nil
        return PureParserResult(status: status, output: output, errorOffset: errorOffset)
    }
}

private extension PureParserStatus {
    init(cStatus: pure_parser_status_t) {
        switch cStatus {
        case PURE_PARSER_STATUS_SUCCESS: self = .success
        case PURE_PARSER_STATUS_ERR_PARSE: self = .parseError
        case PURE_PARSER_STATUS_ERR_RESOLVE: self = .resolveError
        default: self = .invalidInput
        }
    }
}
