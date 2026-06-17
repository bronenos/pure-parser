(function (global) {
  function bridge() {
    if (global.__pureParserBridge) return global.__pureParserBridge;
    var factory = require("./pure_parser.js");
    var module = factory();
    if (module && typeof module.then === "function") {
      throw new Error("PureParser Emscripten module must be built with synchronous initialization");
    }

    function string(value) {
      var length = module.lengthBytesUTF8(value) + 1;
      var ptr = module._malloc(length);
      module.stringToUTF8(value, ptr, length);
      return ptr;
    }

    function withStrings(values, body) {
      var pointers = values.map(string);
      try {
        return body(pointers);
      } finally {
        pointers.forEach(function (ptr) { module._free(ptr); });
      }
    }

    function config(elementToken, blockOpenerToken, blockCloserToken, separatorToken, aliasToken, escapeToken) {
      var configPtr = module._malloc(24);
      [elementToken, blockOpenerToken, blockCloserToken, separatorToken, aliasToken, escapeToken].forEach(function (value, index) {
        module.setValue(configPtr + index * 4, string(value), "i32");
      });
      return configPtr;
    }

    function freeConfig(configPtr) {
      for (var index = 0; index < 6; index++) {
        var fieldPtr = module.getValue(configPtr + index * 4, "i32");
        if (fieldPtr) module._free(fieldPtr);
      }
      module._free(configPtr);
    }

    global.__pureParserBridge = {
      module: module,
      createParser: function (elementToken, blockOpenerToken, blockCloserToken, separatorToken, aliasToken, escapeToken) {
        var parserPtr = module._malloc(4);
        var configPtr = config(elementToken, blockOpenerToken, blockCloserToken, separatorToken, aliasToken, escapeToken);
        try {
          module._pure_parser_init(parserPtr, configPtr);
          return parserPtr;
        } finally {
          freeConfig(configPtr);
        }
      },
      destroyParser: function (parserPtr) {
        module._pure_parser_destroy(parserPtr);
        module._free(parserPtr);
      },
      reset: function (parserPtr) {
        module._pure_parser_reset(parserPtr);
      },
      assignVar: function (parserPtr, name, value) {
        withStrings([name, value], function (p) { module._pure_parser_assign_var(parserPtr, p[0], p[1]); });
      },
      discardVar: function (parserPtr, name) {
        withStrings([name], function (p) { module._pure_parser_discard_var(parserPtr, p[0]); });
      },
      enableAlias: function (parserPtr, name) {
        withStrings([name], function (p) { module._pure_parser_enable_alias(parserPtr, p[0]); });
      },
      discardAlias: function (parserPtr, name) {
        withStrings([name], function (p) { module._pure_parser_discard_alias(parserPtr, p[0]); });
      },
      executeEx: function (parserPtr, formula, collapseSpaces, resetOnFinish) {
        return withStrings([formula], function (p) {
          var resultPtr = module._malloc(16);
          try {
            var status = module._pure_parser_execute_ex(parserPtr, p[0], collapseSpaces ? 1 : 0, resetOnFinish ? 1 : 0, resultPtr);
            var outputPtr = module.getValue(resultPtr + 4, "i32");
            var outputLen = module.getValue(resultPtr + 8, "i32");
            var errorOffset = module.getValue(resultPtr + 12, "i32");
            return {
              status: status,
              output: outputPtr && outputLen > 0 ? module.UTF8ToString(outputPtr) : "",
              errorOffset: errorOffset
            };
          } finally {
            module._pure_result_free(resultPtr);
            module._free(resultPtr);
          }
        });
      }
    };

    return global.__pureParserBridge;
  }

  global.webCreateParser = function (elementToken, blockOpenerToken, blockCloserToken, separatorToken, aliasToken, escapeToken) {
    return bridge().createParser(elementToken, blockOpenerToken, blockCloserToken, separatorToken, aliasToken, escapeToken);
  };
  global.webDestroyParser = function (parserPtr) { bridge().destroyParser(parserPtr); };
  global.webReset = function (parserPtr) { bridge().reset(parserPtr); };
  global.webAssignVar = function (parserPtr, name, value) { bridge().assignVar(parserPtr, name, value); };
  global.webDiscardVar = function (parserPtr, name) { bridge().discardVar(parserPtr, name); };
  global.webEnableAlias = function (parserPtr, name) { bridge().enableAlias(parserPtr, name); };
  global.webDiscardAlias = function (parserPtr, name) { bridge().discardAlias(parserPtr, name); };
  global.webExecuteEx = function (parserPtr, formula, collapseSpaces, resetOnFinish) {
    return bridge().executeEx(parserPtr, formula, collapseSpaces, resetOnFinish);
  };
})(typeof globalThis !== "undefined" ? globalThis : this);
