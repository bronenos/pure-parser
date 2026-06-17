package dev.bronenos.pureparser

import kotlinx.coroutines.test.runTest

/**
 * Runs a parser test with platform-specific setup (web preload, etc.).
 */
fun runParserTest(testBody: suspend () -> Unit) = runTest {
    prepareParserTests()
    testBody()
}

expect suspend fun prepareParserTests()
