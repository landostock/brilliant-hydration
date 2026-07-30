// SPDX-License-Identifier: MPL-2.0

package com.brillianthydration.companion

import org.junit.Assert.assertEquals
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

    @Test
    fun acceptsReleaseOnlyWhenMatchingCompanionApkExists() {
        val release = parseCompanionRelease(
            releasePayload(
                version = "0.7.3",
                assetName = "brilliant-hydration-companion-0.7.3.apk",
            ),
        )

        assertEquals("0.7.3", release.versionName)
        assertEquals(
            "https://github.com/landostock/brilliant-hydration/releases/tag/v0.7.3",
            release.releaseUrl,
        )
    }

    @Test
    fun rejectsWatchOnlyOrUnexpectedDownloadRelease() {
        listOf(
            releasePayload(version = "0.7.3", assetName = "brilliant-hydration.pbw"),
            releasePayload(
                version = "0.7.3",
                assetName = "brilliant-hydration-companion-0.7.3.apk",
                downloadUrl = "https://example.com/brilliant-hydration-companion-0.7.3.apk",
            ),
        ).forEach { payload ->
            assertTrue(runCatching { parseCompanionRelease(payload) }.isFailure)
        }
    }

    private fun releasePayload(
        version: String,
        assetName: String,
        downloadUrl: String =
            "https://github.com/landostock/brilliant-hydration/releases/download/" +
                "v$version/$assetName",
    ) = """
        {
          "tag_name": "v$version",
          "html_url": "https://github.com/landostock/brilliant-hydration/releases/tag/v$version",
          "assets": [
            {
              "name": "$assetName",
              "browser_download_url": "$downloadUrl"
            }
          ]
        }
    """.trimIndent()
}
