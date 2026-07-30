// SPDX-License-Identifier: MPL-2.0

package com.brillianthydration.companion

import org.apache.commons.csv.CSVFormat
import java.io.Reader
import java.io.StringReader
import java.time.LocalDate
import java.util.Locale

enum class HydrationImportMode {
    FILL_EMPTY,
    REPLACE_MATCHING,
}

data class HydrationCsvRow(
    val dateKey: Int,
    val totalMl: Int,
    val targetMl: Int,
)

data class HydrationImportPreview(
    val fileName: String,
    val rows: List<HydrationCsvRow>,
    val mode: HydrationImportMode,
    val importable: Int,
    val unchanged: Int,
)

data class HydrationImportResult(
    val imported: Int,
    val unchanged: Int,
)

enum class HydrationCsvError {
    FILE,
    INVALID_ROW,
    DUPLICATE_DATE,
    OUT_OF_RANGE,
}

class HydrationCsvException(
    val reason: HydrationCsvError,
    val lineNumber: Long = 0,
    cause: Throwable? = null,
) : IllegalArgumentException(reason.name, cause)

object HydrationCsvImporter {
    const val MAX_FILE_CHARS = 512 * 1024
    const val MIN_TARGET_ML = 250
    const val MAX_TARGET_ML = 10_000
    const val MIN_AMOUNT_ML = 1
    const val MAX_AMOUNT_ML = 99_999

    fun readAndParse(
        reader: Reader,
        today: LocalDate = LocalDate.now(),
    ): List<HydrationCsvRow> {
        val text = readLimited(reader).removePrefix("\uFEFF")
        if (text.isBlank()) {
            throw HydrationCsvException(HydrationCsvError.FILE)
        }

        val records = parseRecords(text)
        val firstDataIndex = if (records.firstOrNull()?.let(::isHeader) == true) 1 else 0
        if (firstDataIndex >= records.size) {
            throw HydrationCsvException(HydrationCsvError.FILE)
        }

        val earliestDate = today.minusDays(30)
        val seenDates = mutableSetOf<Int>()
        return records.drop(firstDataIndex).mapIndexed { index, record ->
            val lineNumber = (index + firstDataIndex + 1).toLong()
            if (record.size != 3) {
                throw HydrationCsvException(
                    reason = HydrationCsvError.INVALID_ROW,
                    lineNumber = lineNumber,
                )
            }

            val date = runCatching { LocalDate.parse(record[0].trim()) }
                .getOrElse {
                    throw HydrationCsvException(
                        reason = HydrationCsvError.INVALID_ROW,
                        lineNumber = lineNumber,
                        cause = it,
                    )
                }
            val amountMl = parseMilliliters(
                value = record[1],
                lineNumber = lineNumber,
                validRange = MIN_AMOUNT_ML..MAX_AMOUNT_ML,
            )
            val targetMl = parseMilliliters(
                value = record[2],
                lineNumber = lineNumber,
                validRange = MIN_TARGET_ML..MAX_TARGET_ML,
            )

            if (date < earliestDate || date > today) {
                throw HydrationCsvException(
                    reason = HydrationCsvError.OUT_OF_RANGE,
                    lineNumber = lineNumber,
                )
            }

            val dateKey = HydrationDay.dateKey(date)
            if (!seenDates.add(dateKey)) {
                throw HydrationCsvException(
                    reason = HydrationCsvError.DUPLICATE_DATE,
                    lineNumber = lineNumber,
                )
            }
            HydrationCsvRow(
                dateKey = dateKey,
                totalMl = amountMl,
                targetMl = targetMl,
            )
        }
    }

    private fun readLimited(reader: Reader): String {
        val output = StringBuilder()
        val buffer = CharArray(4096)
        reader.use {
            while (true) {
                val count = it.read(buffer)
                if (count < 0) break
                if (output.length + count > MAX_FILE_CHARS) {
                    throw HydrationCsvException(HydrationCsvError.FILE)
                }
                output.append(buffer, 0, count)
            }
        }
        return output.toString()
    }

    private fun parseRecords(text: String): List<List<String>> {
        val candidates = DELIMITERS.mapNotNull { delimiter ->
            runCatching {
                val format = CSVFormat.DEFAULT.builder()
                    .setDelimiter(delimiter)
                    .setIgnoreEmptyLines(true)
                    .setIgnoreSurroundingSpaces(true)
                    .setTrim(true)
                    .get()
                val rows = format.parse(StringReader(text)).use { parser ->
                    parser.records.map { record ->
                        (0 until record.size()).map(record::get)
                    }
                }
                rows.takeIf { parsed ->
                    parsed.isNotEmpty() && parsed.all { it.size == 3 }
                }
            }.getOrNull()
        }
        return candidates.maxByOrNull(List<List<String>>::size)
            ?: throw HydrationCsvException(HydrationCsvError.FILE)
    }

    private fun isHeader(record: List<String>): Boolean {
        if (record.size != 3) return false
        return record[0].trim().lowercase(Locale.ROOT) in DATE_HEADERS &&
            record[1].trim().lowercase(Locale.ROOT) in AMOUNT_HEADERS &&
            record[2].trim().lowercase(Locale.ROOT) in TARGET_HEADERS
    }

    private fun parseMilliliters(
        value: String,
        lineNumber: Long,
        validRange: IntRange,
    ): Int =
        value.trim()
            .takeIf { it.matches(WHOLE_MILLILITERS) }
            ?.toIntOrNull()
            ?.takeIf { it in validRange }
            ?: throw HydrationCsvException(
                reason = HydrationCsvError.INVALID_ROW,
                lineNumber = lineNumber,
            )

    private val TARGET_HEADERS = setOf(
        "goal",
        "target",
        "daily goal",
        "daily target",
        "tagesziel",
        "ziel",
        "meta",
        "objetivo",
        "objectif",
        "obiettivo",
        "cel",
        "celo",
        "ціль",
        "цель",
        "每日目标",
        "每日目標",
    )

    private val WHOLE_MILLILITERS = Regex("""\d{1,5}""")
    private val DELIMITERS = listOf(',', ';', '\t', '|')
    private val DATE_HEADERS = setOf(
        "date",
        "datum",
        "fecha",
        "data",
        "дата",
        "日期",
    )
    private val AMOUNT_HEADERS = setOf(
        "ml",
        "milliliters",
        "millilitres",
        "milliliter",
        "menge",
        "amount",
        "water",
        "wasser",
        "cantidad",
        "quantidade",
        "объем",
        "обʼєм",
        "毫升",
    )
}

internal fun shouldImportHydrationRow(
    existing: HydrationDay?,
    incomingTotalMl: Int,
    incomingTargetMl: Int,
    mode: HydrationImportMode,
): Boolean {
    if (
        existing?.totalMl == incomingTotalMl &&
        existing.targetMl == incomingTargetMl
    ) {
        return false
    }
    return mode == HydrationImportMode.REPLACE_MATCHING ||
        existing == null ||
        existing.totalMl == 0
}
