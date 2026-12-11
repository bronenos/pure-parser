(function (global) {
  var preloadPromise = null;
  var bundledPureParserFactory = null;
  var bridgeScriptUrl = globalThis.document && globalThis.document.currentScript && globalThis.document.currentScript.src;

  try {
    bundledPureParserFactory = require("./pure_parser.js");
  } catch (error) {
    bundledPureParserFactory = null;
  }

  function resolveResourceUrl(relativePath) {
    if (bridgeScriptUrl) {
      return new URL(relativePath, bridgeScriptUrl).href;
    }
    return relativePath;
  }

  function loadCommonJsModule(relativePath) {
    if (typeof require === "function") {
      try {
        return Promise.resolve(require(relativePath));
      } catch (error) {
        // Fall through to fetch-based loading below.
      }
    }

    return fetch(resolveResourceUrl(relativePath)).then(function (response) {
      if (!response.ok) {
        throw new Error("Failed to fetch " + relativePath + " (" + response.status + ")");
      }
      return response.text();
    }).then(function (source) {
      var module = { exports: {} };
      var localRequire = typeof require === "function" ? require : function () {
        throw new Error("require is not available while loading " + relativePath);
      };
      // eslint-disable-next-line no-new-func
      new Function("module", "exports", "require", source)(module, module.exports, localRequire);
      return module.exports.default || module.exports;
    });
  }

  function loadPureParserFactory() {
    if (bundledPureParserFactory) {
      return Promise.resolve(bundledPureParserFactory);
    }

    return loadCommonJsModule("./pure_parser.js");
  }

  function createBridge(module) {
    // The registry holds only the resource record, never the JS owner or Kotlin wrapper.
    var registry = typeof global.FinalizationRegistry === "function"
      ? new global.FinalizationRegistry(release)
      : null;

    function release(resource) {
      var parserPtr = resource.parserPtr;
      if (!parserPtr) return;
      resource.parserPtr = 0;
      if (registry) registry.unregister(resource);
      module._pure_parser_destroy(parserPtr);
      module._free(parserPtr);
    }

    function livePointer(owner) {
      var parserPtr = owner.resource.parserPtr;
      if (!parserPtr) throw new Error("PureParser web handle is not available");
      return parserPtr;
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

    return {
      module: module,
      createParser: function (elementToken, blockOpenerToken, blockCloserToken, separatorToken, aliasToken, escapeToken) {
        var parserPtr = module._malloc(4);
        if (!parserPtr) throw new Error("Failed to initialize PureParser web handle");
        try {
          var configPtr = config(elementToken, blockOpenerToken, blockCloserToken, separatorToken, aliasToken, escapeToken);
          try {
            module._pure_parser_init(parserPtr, configPtr);
          } finally {
            freeConfig(configPtr);
          }
        } catch (error) {
          module._free(parserPtr);
          throw error;
        }

        var resource = { parserPtr: parserPtr };
        var owner = { resource: resource };
        try {
          if (registry) registry.register(owner, resource, resource);
        } catch (error) {
          release(resource);
          throw error;
        }
        return owner;
      },
      destroyParser: function (owner) {
        release(owner.resource);
      },
      reset: function (owner) {
        module._pure_parser_reset(livePointer(owner));
      },
      assignVar: function (owner, name, value) {
        var parserPtr = livePointer(owner);
        withStrings([name, value], function (p) { module._pure_parser_assign_var(parserPtr, p[0], p[1]); });
      },
      discardVar: function (owner, name) {
        var parserPtr = livePointer(owner);
        withStrings([name], function (p) { module._pure_parser_discard_var(parserPtr, p[0]); });
      },
      enableAlias: function (owner, name) {
        var parserPtr = livePointer(owner);
        withStrings([name], function (p) { module._pure_parser_enable_alias(parserPtr, p[0]); });
      },
      discardAlias: function (owner, name) {
        var parserPtr = livePointer(owner);
        withStrings([name], function (p) { module._pure_parser_discard_alias(parserPtr, p[0]); });
      },
      executeEx: function (owner, formula, collapseSpaces, resetOnFinish) {
        var parserPtr = livePointer(owner);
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
  }

  function installGlobals(bridge) {
    global.__pureParserBridge = bridge;
    global.webCreateParser = function (elementToken, blockOpenerToken, blockCloserToken, separatorToken, aliasToken, escapeToken) {
      return bridge.createParser(elementToken, blockOpenerToken, blockCloserToken, separatorToken, aliasToken, escapeToken);
    };
    global.webDestroyParser = bridge.destroyParser;
    global.webReset = bridge.reset;
    global.webAssignVar = bridge.assignVar;
    global.webDiscardVar = bridge.discardVar;
    global.webEnableAlias = bridge.enableAlias;
    global.webDiscardAlias = bridge.discardAlias;
    global.webExecuteEx = bridge.executeEx;
    global.webCacheExecuteEx = function (owner, formula, collapseSpaces, resetOnFinish) {
      global.__pureParserExecuteCache = global.webExecuteEx(owner, formula, collapseSpaces, resetOnFinish);
      return global.__pureParserExecuteCache.status;
    };
    global.webCachedExecuteOutput = function () {
      return global.__pureParserExecuteCache.output;
    };
    global.webCachedExecuteErrorOffset = function () {
      return global.__pureParserExecuteCache.errorOffset;
    };
  }

  global.pureParserBridgePreload = function () {
    if (global.__pureParserBridge) {
      return Promise.resolve();
    }
    if (preloadPromise) {
      return preloadPromise;
    }

    preloadPromise = loadPureParserFactory().then(function (factory) {
      return Promise.resolve(factory({}));
    }).then(function (module) {
      installGlobals(createBridge(module));
    });

    return preloadPromise;
  };

  global.webCreateParser = function () {
    throw new Error("PureParser bridge is not loaded. Call pureParserBridgePreload() first.");
  };
  global.webDestroyParser = global.webCreateParser;
  global.webReset = global.webCreateParser;
  global.webAssignVar = global.webCreateParser;
  global.webDiscardVar = global.webCreateParser;
  global.webEnableAlias = global.webCreateParser;
  global.webDiscardAlias = global.webCreateParser;
  global.webExecuteEx = global.webCreateParser;
  global.webCacheExecuteEx = global.webCreateParser;
  global.webCachedExecuteOutput = global.webCreateParser;
  global.webCachedExecuteErrorOffset = global.webCreateParser;
})(typeof globalThis !== "undefined" ? globalThis : this);
