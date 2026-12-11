package dev.bronenos.pureparser

import kotlin.test.Test
import kotlin.test.assertEquals

/** JVM-only tests; shared contract lives in [PureParserTests] (commonTest). */
class PureParserJvmTests {
    @Test
    fun nativeLibraryLoadsFromClasspathWithoutJavaLibraryPath() = runParserTest {
        val original = System.getProperty("java.library.path")
        try {
            System.setProperty("java.library.path", "")
            val parser = PureParser(PureParserConfig.standard)
            parser.assign(variable = "name", value = "JVM")
            assertEquals(
                "Hello, JVM",
                parser.execute("Hello, &name", collapseSpaces = true, resetOnFinish = true),
            )
        } finally {
            if (original != null) {
                System.setProperty("java.library.path", original)
            } else {
                System.clearProperty("java.library.path")
            }
        }
    }
}
