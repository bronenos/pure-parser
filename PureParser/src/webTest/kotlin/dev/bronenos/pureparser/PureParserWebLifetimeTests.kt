package dev.bronenos.pureparser

import kotlinx.coroutines.test.runTest
import kotlin.js.js
import kotlin.test.Test
import kotlin.test.assertEquals
import kotlin.test.assertTrue

class PureParserWebLifetimeTests {
    @Test
    fun sameOwnerIsRegisteredAndUsedAcrossExecutions() = runTest {
        PureParserWeb.preload()
        installOwnerProbe()
        try {
            val parser = PureParser(PureParserConfig.standard)
            try {
                parser.assign("name", "first")
                assertEquals("Hello, first", parser.execute("Hello, &name", true, true))
                parser.assign("name", "second")
                assertEquals("Bye, second", parser.executeEx("Bye, &name", false, false).output)
                parser.reset()
                assertTrue(sawRegisteredOwner(), "reset must use the same JS object registered at creation")
            } finally {
                parser.destroyForTest()
            }
        } finally {
            removeOwnerProbe()
        }
    }
}

private fun installOwnerProbe(): Unit = js("""
    (function() {
        var proto = FinalizationRegistry.prototype;
        var register = proto.register;
        var reset = globalThis.webReset;
        var probe = { matched: false };
        var targetRef;
        proto.register = function(target, held, token) {
            targetRef = new WeakRef(target);
            return register.call(this, target, held, token);
        };
        globalThis.webReset = function(owner) {
            probe.matched = !!targetRef && targetRef.deref() === owner;
            return reset(owner);
        };
        probe.remove = function() {
            proto.register = register;
            globalThis.webReset = reset;
            delete globalThis.pureParserTestOwnerProbe;
        };
        globalThis.pureParserTestOwnerProbe = probe;
    })()
""")

private fun sawRegisteredOwner(): Boolean = js("globalThis.pureParserTestOwnerProbe.matched")

private fun removeOwnerProbe(): Unit = js("globalThis.pureParserTestOwnerProbe.remove()")
