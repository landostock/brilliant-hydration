// SPDX-License-Identifier: MPL-2.0

package com.brillianthydration.companion

import android.content.Context
import androidx.core.content.edit
import org.json.JSONObject
import java.net.HttpURLConnection
import java.net.URI
import java.net.URL
import java.time.Instant

internal data class AppRelease(
    val versionName: String,
    val releaseUrl: String,
)

internal sealed interface UpdateCheckResult {
    data class Available(val release: AppRelease) : UpdateCheckResult
    data object Current : UpdateCheckResult
    data object Failed : UpdateCheckResult
}

internal class GitHubUpdateChecker(private val context: Context) {
    private companion object {
        const val LATEST_RELEASE_API =
            "https://api.github.com/repos/landostock/brilliant-hydration/releases/latest"
        const val GITHUB_HOST = "github.com"
        const val CHECK_INTERVAL_SECONDS = 24 * 60 * 60L
        const val CONNECT_TIMEOUT_MS = 6_000
        const val READ_TIMEOUT_MS = 8_000
        const val PREFS_NAME = "github_updates"
        const val LAST_CHECKED_AT = "last_checked_at"
    }

    private val preferences =
        context.getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE)

    fun isAutomaticCheckDue(now: Long = Instant.now().epochSecond): Boolean {
        val lastCheckedAt = preferences.getLong(LAST_CHECKED_AT, 0)
        return lastCheckedAt <= 0 || now - lastCheckedAt >= CHECK_INTERVAL_SECONDS
    }

    suspend fun check(currentVersion: String): UpdateCheckResult {
        val result = runCatching { fetchLatestRelease() }
            .map { release ->
                if (isNewerVersion(release.versionName, currentVersion)) {
                    UpdateCheckResult.Available(release)
                } else {
                    UpdateCheckResult.Current
                }
            }
            .getOrElse { UpdateCheckResult.Failed }

        preferences.edit {
            putLong(LAST_CHECKED_AT, Instant.now().epochSecond)
        }
        return result
    }

    private fun fetchLatestRelease(): AppRelease {
        val connection = URL(LATEST_RELEASE_API).openConnection() as HttpURLConnection
        return try {
            connection.requestMethod = "GET"
            connection.connectTimeout = CONNECT_TIMEOUT_MS
            connection.readTimeout = READ_TIMEOUT_MS
            connection.setRequestProperty(
                "Accept",
                "application/vnd.github+json",
            )
            connection.setRequestProperty(
                "User-Agent",
                "Brilliant-Hydration-Android/${BuildConfig.VERSION_NAME}",
            )
            if (connection.responseCode != HttpURLConnection.HTTP_OK) {
                error("GitHub returned ${connection.responseCode}")
            }

            val payload = connection.inputStream.bufferedReader(Charsets.UTF_8).use { it.readText() }
            parseCompanionRelease(payload)
        } finally {
            connection.disconnect()
        }
    }
}

internal fun parseCompanionRelease(payload: String): AppRelease {
    val json = JSONObject(payload)
    val versionName = json.getString("tag_name").removePrefix("v")
    val releaseUrl = json.getString("html_url")
    require(URI(releaseUrl).run { scheme == "https" && host == "github.com" })
    require(SemanticVersion.parse(versionName) != null)

    val expectedApk = "brilliant-hydration-companion-$versionName.apk"
    val assets = json.getJSONArray("assets")
    require(
        (0 until assets.length()).any { index ->
            val asset = assets.getJSONObject(index)
            asset.optString("name") == expectedApk &&
                asset.optString("browser_download_url").let { downloadUrl ->
                    runCatching {
                        URI(downloadUrl).run {
                            scheme == "https" &&
                                (host == "github.com" || host == "objects.githubusercontent.com")
                        }
                    }.getOrDefault(false)
                }
        },
    )
    return AppRelease(versionName = versionName, releaseUrl = releaseUrl)
}

internal data class SemanticVersion(
    val major: Int,
    val minor: Int,
    val patch: Int,
) : Comparable<SemanticVersion> {
    override fun compareTo(other: SemanticVersion): Int =
        compareValuesBy(this, other, SemanticVersion::major, SemanticVersion::minor)
            .takeIf { it != 0 }
            ?: patch.compareTo(other.patch)

    companion object {
        private val pattern = Regex("""^v?(\d+)\.(\d+)\.(\d+)(?:[-+].*)?$""")

        fun parse(value: String): SemanticVersion? {
            val match = pattern.matchEntire(value.trim()) ?: return null
            return runCatching {
                SemanticVersion(
                    major = match.groupValues[1].toInt(),
                    minor = match.groupValues[2].toInt(),
                    patch = match.groupValues[3].toInt(),
                )
            }.getOrNull()
        }
    }
}

internal fun isNewerVersion(candidate: String, current: String): Boolean {
    val candidateVersion = SemanticVersion.parse(candidate) ?: return false
    val currentVersion = SemanticVersion.parse(current) ?: return false
    return candidateVersion > currentVersion
}
