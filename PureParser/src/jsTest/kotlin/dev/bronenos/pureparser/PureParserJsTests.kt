package dev.bronenos.pureparser

import kotlin.test.Test
import kotlin.test.assertEquals
import kotlinx.coroutines.test.runTest

/** JS browser smoke; shared contract lives in [PureParserTests] (commonTest). */
class PureParserJsTests {
    @Test
    fun webPreloadContract() = runTest {
        PureParserWeb.preload()
        val parser = PureParser(PureParserConfig.standard)
        parser.assign(variable = "name", value = "Web")
        assertEquals(
            "Hello, Web",
            parser.execute("Hello, &name", collapseSpaces = true, resetOnFinish = true),
        )
    }
}
