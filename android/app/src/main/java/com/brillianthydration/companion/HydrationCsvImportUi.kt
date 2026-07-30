// SPDX-License-Identifier: MPL-2.0

package com.brillianthydration.companion

import androidx.compose.foundation.background
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.selection.selectable
import androidx.compose.foundation.selection.selectableGroup
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.ButtonDefaults
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.RadioButton
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.res.stringResource
import androidx.compose.ui.semantics.Role
import androidx.compose.ui.text.font.FontFamily
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp

@Composable
internal fun HydrationCsvImportSection(
    busy: Boolean,
    onChooseCsv: (HydrationImportMode) -> Unit,
) {
    var selectedModeIndex by rememberSaveable { mutableIntStateOf(0) }
    val selectedMode = if (selectedModeIndex == 0) {
        HydrationImportMode.FILL_EMPTY
    } else {
        HydrationImportMode.REPLACE_MATCHING
    }

    Column(
        modifier = Modifier.padding(horizontal = 20.dp, vertical = 22.dp),
    ) {
        SectionLabel(stringResource(R.string.data_import))
        Text(
            text = stringResource(R.string.csv_format_help),
            color = MaterialTheme.colorScheme.onSurfaceVariant,
            style = MaterialTheme.typography.bodyMedium,
            modifier = Modifier.padding(top = 10.dp),
        )
        Text(
            text = stringResource(R.string.csv_example),
            color = MaterialTheme.colorScheme.onSurface,
            style = MaterialTheme.typography.bodyMedium.copy(
                fontFamily = FontFamily.Monospace,
            ),
            modifier = Modifier
                .padding(top = 10.dp, bottom = 14.dp)
                .background(
                    color = MaterialTheme.colorScheme.surfaceVariant,
                    shape = RoundedCornerShape(4.dp),
                )
                .padding(horizontal = 10.dp, vertical = 7.dp),
        )
        Column(modifier = Modifier.selectableGroup()) {
            ImportModeRow(
                title = stringResource(R.string.csv_fill_empty),
                description = stringResource(R.string.csv_fill_empty_description),
                selected = selectedMode == HydrationImportMode.FILL_EMPTY,
                onClick = { selectedModeIndex = 0 },
            )
            ImportModeRow(
                title = stringResource(R.string.csv_replace_matching),
                description = stringResource(R.string.csv_replace_matching_description),
                selected = selectedMode == HydrationImportMode.REPLACE_MATCHING,
                onClick = { selectedModeIndex = 1 },
            )
        }
        OutlinedButton(
            onClick = { onChooseCsv(selectedMode) },
            enabled = !busy,
            modifier = Modifier.padding(top = 10.dp),
        ) {
            Text(stringResource(R.string.choose_csv))
        }
    }
}

@Composable
private fun ImportModeRow(
    title: String,
    description: String,
    selected: Boolean,
    onClick: () -> Unit,
) {
    Row(
        modifier = Modifier
            .fillMaxWidth()
            .selectable(
                selected = selected,
                onClick = onClick,
                role = Role.RadioButton,
            )
            .padding(vertical = 8.dp),
        verticalAlignment = Alignment.Top,
    ) {
        RadioButton(
            selected = selected,
            onClick = null,
        )
        Spacer(Modifier.width(8.dp))
        Column(modifier = Modifier.weight(1f)) {
            Text(
                text = title,
                style = MaterialTheme.typography.titleSmall,
                fontWeight = FontWeight.SemiBold,
            )
            Text(
                text = description,
                color = MaterialTheme.colorScheme.onSurfaceVariant,
                style = MaterialTheme.typography.bodySmall,
            )
        }
    }
}

@Composable
internal fun HydrationCsvImportDialog(
    preview: HydrationImportPreview,
    busy: Boolean,
    onConfirm: () -> Unit,
    onDismiss: () -> Unit,
) {
    val replacing = preview.mode == HydrationImportMode.REPLACE_MATCHING
    AlertDialog(
        onDismissRequest = {
            if (!busy) onDismiss()
        },
        title = {
            Text(stringResource(R.string.csv_import_title))
        },
        text = {
            Column {
                Text(
                    text = preview.fileName,
                    style = MaterialTheme.typography.titleSmall,
                    maxLines = 1,
                    overflow = TextOverflow.Ellipsis,
                )
                Text(
                    text = stringResource(
                        R.string.csv_preview_counts,
                        preview.rows.size,
                        preview.importable,
                    ),
                    color = MaterialTheme.colorScheme.onSurfaceVariant,
                    style = MaterialTheme.typography.bodyMedium,
                    modifier = Modifier.padding(top = 4.dp),
                )
                Text(
                    text = stringResource(
                        if (replacing) {
                            R.string.csv_replace_warning
                        } else {
                            R.string.csv_fill_confirmation
                        },
                    ),
                    color = if (replacing) {
                        MaterialTheme.colorScheme.error
                    } else {
                        MaterialTheme.colorScheme.onSurfaceVariant
                    },
                    style = MaterialTheme.typography.bodyMedium,
                    fontWeight = if (replacing) FontWeight.SemiBold else FontWeight.Normal,
                    modifier = Modifier.padding(top = 16.dp),
                )
            }
        },
        confirmButton = {
            TextButton(
                onClick = onConfirm,
                enabled = !busy && preview.importable > 0,
                colors = if (replacing) {
                    ButtonDefaults.textButtonColors(
                        contentColor = MaterialTheme.colorScheme.error,
                    )
                } else {
                    ButtonDefaults.textButtonColors()
                },
            ) {
                Text(
                    stringResource(
                        if (replacing) {
                            R.string.csv_import_replace
                        } else {
                            R.string.csv_import_fill
                        },
                    ),
                )
            }
        },
        dismissButton = {
            TextButton(onClick = onDismiss, enabled = !busy) {
                Text(stringResource(R.string.cancel))
            }
        },
    )
}
