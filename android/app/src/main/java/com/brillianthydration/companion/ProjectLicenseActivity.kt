// SPDX-License-Identifier: MPL-2.0

package com.brillianthydration.companion

import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.fillMaxSize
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
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp

class ProjectLicenseActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()
        val license = LICENSE_FILES.joinToString(separator = "\n\n") { fileName ->
            assets.open(fileName).bufferedReader(Charsets.UTF_8).use { it.readText() }
        }
        setContent {
            BrilliantTheme {
                ProjectLicenseScreen(
                    license = license,
                    onClose = ::finish,
                )
            }
        }
    }

    private companion object {
        val LICENSE_FILES = listOf(
            "project_license_notice.txt",
            "project_mpl_2_0.txt",
        )
    }
}

@Composable
private fun ProjectLicenseScreen(
    license: String,
    onClose: () -> Unit,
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
            Text(
                text = stringResource(R.string.software_license),
                style = MaterialTheme.typography.headlineMedium,
                fontWeight = FontWeight.Bold,
                modifier = Modifier.padding(vertical = 16.dp),
            )
            Text(
                text = license,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
                fontFamily = FontFamily.Monospace,
                style = MaterialTheme.typography.bodySmall,
            )
        }
    }
}
