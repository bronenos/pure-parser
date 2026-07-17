//
//  PureParser.swift
//  PureParser
//
//  Copyright © 2019-2026 bronenos All rights reserved.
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

public struct PureParserConfig {
    public var elementToken: String
    public var blockOpenerToken: String
    public var blockCloserToken: String
    public var separatorToken: String
    public var aliasToken: String
    public var escapeToken: String?

    public init(
        elementToken: String,
        blockOpenerToken: String,
        blockCloserToken: String,
        separatorToken: String,
        aliasToken: String,
        escapeToken: String? = nil
    ) {
        self.elementToken = elementToken
        self.blockOpenerToken = blockOpenerToken
        self.blockCloserToken = blockCloserToken
        self.separatorToken = separatorToken
        self.aliasToken = aliasToken
        self.escapeToken = escapeToken
    }

    public static var standard: PureParserConfig {
        var cConfig = pure_parser_config_t()
        pure_parser_config_set_default(&cConfig)
        return PureParserConfig(cConfig: cConfig)
    }

    fileprivate init(cConfig: pure_parser_config_t) {
        elementToken = PureParserConfig.string(from: cConfig.element_token)
        blockOpenerToken = PureParserConfig.string(from: cConfig.block_opener_token)
        blockCloserToken = PureParserConfig.string(from: cConfig.block_closer_token)
        separatorToken = PureParserConfig.string(from: cConfig.separator_token)
        aliasToken = PureParserConfig.string(from: cConfig.alias_token)
        let escape = PureParserConfig.string(from: cConfig.escape_token)
        escapeToken = escape.isEmpty ? nil : escape
    }

    private static func string(from cString: UnsafePointer<CChar>?) -> String {
        if let cString = cString {
            return String(cString: cString)
        }
        else {
            return ""
        }
    }
}

public protocol IPureParser: AnyObject {
    func assign(variable name: String, value: String?)
    func activate(alias: String, _ rule: Bool)
    func reset()
    func execute(_ formula: String, collapseSpaces: Bool, resetOnFinish: Bool) -> String
    func executeEx(_ formula: String, collapseSpaces: Bool, resetOnFinish: Bool) -> PureParserResult
}

@objc(PureParser) public final class PureParser: NSObject, IPureParser {
    private let configBacking: ConfigCStringBacking
    private var parser = pure_parser_t()

    public init(config: PureParserConfig = .standard) {
        configBacking = ConfigCStringBacking(config: config)

        super.init()

        configBacking.withConfig { configPointer in
            pure_parser_init(&parser, configPointer)
        }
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

    @objc public func reset() {
        pure_parser_reset(&parser)
    }

    @objc(execute:collapseSpaces:resetOnFinish:) public func execute(_ formula: String, collapseSpaces: Bool, resetOnFinish: Bool) -> String {
        executeEx(formula, collapseSpaces: collapseSpaces, resetOnFinish: resetOnFinish).output
    }

    public func executeEx(_ formula: String, collapseSpaces: Bool, resetOnFinish: Bool) -> PureParserResult {
        var result = pure_result_t()
        pure_parser_execute_ex(&parser, formula, collapseSpaces, resetOnFinish, &result)

        defer {
            pure_result_free(&result)
        }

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

private final class ConfigCStringBacking {
    private let elementToken: ContiguousArray<CChar>
    private let blockOpenerToken: ContiguousArray<CChar>
    private let blockCloserToken: ContiguousArray<CChar>
    private let separatorToken: ContiguousArray<CChar>
    private let aliasToken: ContiguousArray<CChar>
    private let escapeToken: ContiguousArray<CChar>
    private var cConfig: pure_parser_config_t

    init(config: PureParserConfig) {
        elementToken = ContiguousArray(config.elementToken.utf8CString)
        blockOpenerToken = ContiguousArray(config.blockOpenerToken.utf8CString)
        blockCloserToken = ContiguousArray(config.blockCloserToken.utf8CString)
        separatorToken = ContiguousArray(config.separatorToken.utf8CString)
        aliasToken = ContiguousArray(config.aliasToken.utf8CString)
        escapeToken = ContiguousArray((config.escapeToken ?? "").utf8CString)

        cConfig = pure_parser_config_t()
        cConfig.element_token = elementToken.withUnsafeBufferPointer { $0.baseAddress }
        cConfig.block_opener_token = blockOpenerToken.withUnsafeBufferPointer { $0.baseAddress }
        cConfig.block_closer_token = blockCloserToken.withUnsafeBufferPointer { $0.baseAddress }
        cConfig.separator_token = separatorToken.withUnsafeBufferPointer { $0.baseAddress }
        cConfig.alias_token = aliasToken.withUnsafeBufferPointer { $0.baseAddress }
        cConfig.escape_token = escapeToken.withUnsafeBufferPointer { $0.baseAddress }
    }

    func withConfig(_ body: (UnsafePointer<pure_parser_config_t>) -> Void) {
        withUnsafePointer(to: &cConfig) { body($0) }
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
