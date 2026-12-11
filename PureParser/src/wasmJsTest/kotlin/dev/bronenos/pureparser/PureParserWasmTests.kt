package dev.bronenos.pureparser

import kotlin.test.Test
import kotlin.test.assertEquals
import kotlinx.coroutines.test.runTest

/** Wasm browser smoke; shared contract lives in [PureParserTests] (commonTest). */
class PureParserWasmTests {
    @Test
    fun webPreloadContract() = runTest {
        PureParserWeb.preload()
        val parser = PureParser(PureParserConfig.standard)
        parser.assign(variable = "name", value = "Wasm")
        assertEquals(
            "Hello, Wasm",
            parser.execute("Hello, &name", collapseSpaces = true, resetOnFinish = true),
        )
    }
}
