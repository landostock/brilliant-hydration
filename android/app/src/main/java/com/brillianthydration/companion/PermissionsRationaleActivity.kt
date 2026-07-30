// SPDX-License-Identifier: MPL-2.0

package com.brillianthydration.companion

import android.content.Intent
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.Scaffold
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.ui.Modifier
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import androidx.core.net.toUri

class PermissionsRationaleActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        setContent {
            BrilliantTheme {
                PrivacyScreen(
                    onClose = ::finish,
                    onOpenFullPolicy = {
                        startActivity(
                            Intent(
                                Intent.ACTION_VIEW,
                                PRIVACY_POLICY_URL.toUri(),
                            ),
                        )
                    },
                    onOpenThirdPartyLicenses = {
                        startActivity(
                            Intent(this, ThirdPartyNoticesActivity::class.java),
                        )
                    },
                    onOpenSoftwareLicense = {
                        startActivity(
                            Intent(this, ProjectLicenseActivity::class.java),
                        )
                    },
                )
            }
        }
    }

    private companion object {
        const val PRIVACY_POLICY_URL =
            "https://landostock.github.io/brilliant-hydration/privacy-policy.html"
    }
}

@Composable
private fun PrivacyScreen(
    onClose: () -> Unit,
    onOpenFullPolicy: () -> Unit,
    onOpenThirdPartyLicenses: () -> Unit,
    onOpenSoftwareLicense: () -> Unit,
) {
    Scaffold(containerColor = MaterialTheme.colorScheme.background) { padding ->
        Column(
            modifier = Modifier
                .fillMaxSize()
                .padding(padding)
                .verticalScroll(rememberScrollState())
                .padding(horizontal = 20.dp, vertical = 20.dp),
        ) {
            TextButton(onClick = onClose) {
                Text(stringResource(R.string.close))
            }
            Spacer(Modifier.height(8.dp))
            Text(
                text = stringResource(R.string.privacy_title),
                style = MaterialTheme.typography.headlineMedium,
                fontWeight = FontWeight.Bold,
            )
            Spacer(Modifier.height(24.dp))
            PrivacySection(
                stringResource(R.string.privacy_local_title),
                stringResource(R.string.privacy_local_body),
            )
            PrivacySection(
                stringResource(R.string.privacy_health_title),
                stringResource(R.string.privacy_health_body),
            )
            PrivacySection(
                stringResource(R.string.privacy_backup_title),
                stringResource(R.string.privacy_backup_body),
            )
            PrivacySection(
                stringResource(R.string.privacy_control_title),
                stringResource(R.string.privacy_control_body),
            )
            TextButton(onClick = onOpenFullPolicy) {
                Text(stringResource(R.string.full_privacy_policy))
            }
            TextButton(onClick = onOpenSoftwareLicense) {
                Text(stringResource(R.string.software_license))
            }
            TextButton(onClick = onOpenThirdPartyLicenses) {
                Text(stringResource(R.string.third_party_licenses))
            }
        }
    }
}

@Composable
private fun PrivacySection(title: String, body: String) {
    Text(
        text = title,
        style = MaterialTheme.typography.titleMedium,
        fontWeight = FontWeight.SemiBold,
    )
    Spacer(Modifier.height(6.dp))
    Text(
        text = body,
        color = MaterialTheme.colorScheme.onSurfaceVariant,
        style = MaterialTheme.typography.bodyMedium,
    )
    Spacer(Modifier.height(22.dp))
}
