package com.brillianthydration.companion

import org.junit.Assert.assertFalse
import org.junit.Assert.assertTrue
import org.junit.Test

class GitHubUpdateCheckerTest {
    @Test
    fun detectsNewerSemanticVersion() {
        assertTrue(isNewerVersion("0.7.3", "0.7.2"))
        assertTrue(isNewerVersion("v1.0.0", "0.7.2"))
    }

    @Test
    fun ignoresCurrentOlderAndInvalidVersions() {
        assertFalse(isNewerVersion("0.7.2", "0.7.2"))
        assertFalse(isNewerVersion("0.6.9", "0.7.2"))
        assertFalse(isNewerVersion("latest", "0.7.2"))
    }

    @Test
    fun acceptsReleaseSuffixesWithoutTreatingThemAsAnotherCoreVersion() {
        assertTrue(isNewerVersion("0.7.3-beta.1", "0.7.2"))
        assertFalse(isNewerVersion("0.7.2+12", "0.7.2"))
    }
}
