#include <inttypes.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { LINE_CAP = 128, COLUMN_COUNT = 5 };
static const char header[] = "time_ms,adc,raw_mv,mean_mv,alarm";

typedef enum { LINE_OK, LINE_END, LINE_BAD, LINE_IO } LineStatus;

/* Read a bounded text line, including a final line without a newline. */
static LineStatus read_line(FILE *in, char line[LINE_CAP]) {
    size_t n = 0;
    int ch;
    while ((ch = fgetc(in)) != EOF && ch != '\n') {
        if (ch == 0 || n >= LINE_CAP - 1) return LINE_BAD;
        line[n++] = (char)ch;
    }
    if (ch == EOF && ferror(in)) return LINE_IO;
    if (ch == EOF && n == 0) return LINE_END;
    if (n && line[n - 1] == '\r') --n;
    line[n] = '\0';
    return LINE_OK;
}

/* This device log is a narrow CSV dialect: unquoted, decimal fields only. */
static bool parse_row(const char *p, uint32_t value[COLUMN_COUNT]) {
    for (size_t i = 0; i < COLUMN_COUNT; ++i) {
        uint32_t x = 0;
        if (*p < '0' || *p > '9') return false;
        while (*p >= '0' && *p <= '9') {
            uint32_t d = (uint32_t)(*p++ - '0');
            if (x > (UINT32_MAX - d) / 10u) return false;
            x = x * 10u + d;
        }
        value[i] = x;
        if (i + 1 == COLUMN_COUNT) return *p == '\0';
        if (*p++ != ',') return false;
    }
    return false;
}

static int fail(uint64_t line_no, const char *reason) {
    fprintf(stderr, "Zeile %" PRIu64 ": %s\n", line_no, reason);
    return EXIT_FAILURE;
}

static int check_log(FILE *in) {
    char line[LINE_CAP];
    uint64_t line_no = 1, n = 0, sum = 0, episodes = 0, low = 0;
    uint32_t first = 0, prev = 0, min = 5000, max = 0;
    bool was_alarm = false;
    LineStatus status = read_line(in, line);
    if (status == LINE_IO) return fail(line_no, "Lesefehler.");
    if (status != LINE_OK || strcmp(line, header) != 0)
        return fail(line_no, "Ungueltige oder fehlende Kopfzeile.");

    for (;;) {
        status = read_line(in, line);
        if (status == LINE_END) break;
        ++line_no;
        if (status == LINE_IO) return fail(line_no, "Lesefehler.");
        if (status == LINE_BAD) return fail(line_no, "Zu lang oder kein Text.");
        uint32_t data[COLUMN_COUNT];
        if (!parse_row(line, data))
            return fail(line_no, "Fuenf nichtnegative Ganzzahlen erwartet.");
        if (data[1] > 1023 || data[2] > 5000 ||
            data[3] > 5000 || data[4] > 1)
            return fail(line_no, "ADC, Spannung oder Alarm ausserhalb des Bereichs.");
        if (n > 0 && data[0] <= prev)
            return fail(line_no, "Zeitstempel muss streng ansteigen.");
        if (n == 0) first = data[0];
        prev = data[0];
        ++n;

        if (data[3] < min) min = data[3];
        if (data[3] > max) max = data[3];
        sum += data[3];
        bool alarm = data[4] != 0;
        if (alarm) ++low;
        if (alarm && !was_alarm) ++episodes;
        was_alarm = alarm;
    }
    if (!n) return fail(line_no, "Keine Messwerte.");
    printf("Messzeilen: %" PRIu64 "\n"
           "Zeitspanne (ms): %" PRIu32 "\n"
           "Geglaettet min/max (mV): %" PRIu32 " / %" PRIu32 "\n"
           "Geglaettet Mittel (mV): %.2f\n"
           "Alarmepisoden: %" PRIu64 "\n"
           "Messzeilen mit Alarm: %" PRIu64 "\n",
           n, prev - first, min, max, (double)sum / (double)n, episodes, low);
    return EXIT_SUCCESS;
}

int main(int argc, char **argv) {
    if (argc != 2 || strcmp(argv[1], "--help") == 0) {
        FILE *out = argc == 2 ? stdout : stderr;
        fprintf(out, "Aufruf: %s <messdaten.csv>\n", argv[0]);
        return argc == 2 ? EXIT_SUCCESS : EXIT_FAILURE;
    }
    FILE *in = fopen(argv[1], "rb");
    if (!in) {
        perror(argv[1]);
        return EXIT_FAILURE;
    }
    const int result = check_log(in);
    fclose(in);
    return result;
}
