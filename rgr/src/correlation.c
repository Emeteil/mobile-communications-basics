#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "correlation.h"

double bitseq_correlation(const BitSequence* a, const BitSequence* b)
{
    double sum = 0;

    for (size_t i = 0; i < a->bit_count; i++)
    {
        if (bitseq_get(a, i) == bitseq_get(b, i))
            sum += 1;
        else
            sum -= 1;
    }

    return sum / a->bit_count;
}

void print_autocorrelation_table(const BitSequence* seq)
{
    BitSequence shifted = bitseq_copy(seq);

    printf("%-6s | ", "Shift");

    for (size_t i = 0; i < seq->bit_count; i++)
    {
        printf("%2zu ", i + 1);
    }

    printf("| %12s\n", "Correlation");

    for (size_t k = 0; k <= seq->bit_count; k++)
    {
        printf("%6zu | ", k);

        for (size_t i = 0; i < shifted.bit_count; i++)
        {
            printf("%2d ", bitseq_get(&shifted, i));
        }

        printf("| %12.6f\n",bitseq_correlation(seq, &shifted));

        bitseq_rotate_right(&shifted);
    }

    bitseq_free(&shifted);
}

void print_crosscorrelation_table(const BitSequence* a, const BitSequence* b)
{
    BitSequence shifted = bitseq_copy(b);

    printf("%-6s | ", "Shift");

    for (size_t i = 0; i < a->bit_count; i++)
    {
        printf("%2zu ", i + 1);
    }

    printf("| %12s\n", "Correlation");

    for (size_t k = 0; k <= a->bit_count; k++)
    {
        printf("%6zu | ", k);

        for (size_t i = 0; i < shifted.bit_count; i++)
        {
            printf("%2d ", bitseq_get(&shifted, i));
        }

        printf("| %12.6f\n", bitseq_correlation(a, &shifted));

        bitseq_rotate_right(&shifted);
    }

    bitseq_free(&shifted);
}

// Проверка баланса
bool check_balance(const BitSequence* seq)
{
    size_t zeros = 0;
    size_t ones = 0;

    for (size_t i = 0; i < seq->bit_count; i++)
    {
        if (bitseq_get(seq, i))
            ones++;
        else
            zeros++;
    }

    size_t difference = ones > zeros ? ones - zeros : zeros - ones;

    bool result = difference <= 1;

    printf("\nBalance:\n");
    printf("Zeros: %zu\n", zeros);
    printf("Ones: %zu\n", ones);
    printf("Difference: %zu\n", difference);
    printf("Result: %s\n", result ? "YES" : "NO");

    return result;
}

// Проверка цикличности
bool check_runs(const BitSequence* seq)
{
    size_t n = seq->bit_count;
    size_t* runs = calloc(n + 1, sizeof(size_t));

    if (runs == NULL)
        return false;

    size_t start = 0;

    while (start < n && bitseq_get(seq, start) == bitseq_get(seq, (start + n - 1) % n))
    {
        start++;
    }

    size_t total_runs = 0;
    size_t length = 1;

    for (size_t i = 1; i < n; i++)
    {
        size_t current = (start + i) % n;
        size_t previous = (start + i - 1) % n;

        if (bitseq_get(seq, current) == bitseq_get(seq, previous))
        {
            length++;
        }
        else
        {
            runs[length]++;
            total_runs++;
            length = 1;
        }
    }

    runs[length]++;
    total_runs++;

    bool result = true;
    double expected = total_runs / 2.0;

    printf("\nRuns:\n");
    printf("Total runs: %zu\n", total_runs);
    printf("%-8s | %8s | %8s\n", "Length", "Actual", "Expected");

    for (size_t i = 1; i <= n; i++)
    {
        if (runs[i] != 0 || expected >= 0.5)
        {
            printf("%8zu | %8zu | %8.2f\n", i, runs[i], expected);
        }

        if (fabs(runs[i] - expected) > 1.0) // отклонение более 1 - неудача
            result = false;

        expected /= 2.0;
    }

    printf("Result: %s\n", result ? "YES" : "NO");

    free(runs);

    return result;
}

// Проверка корреляционных свойств
bool check_autocorrelation(const BitSequence* seq, double threshold)
{
    BitSequence shifted = bitseq_copy(seq);

    double peak = bitseq_correlation(seq, &shifted);
    double max_sidelobe = 0;

    for (size_t k = 1; k < seq->bit_count; k++)
    {
        bitseq_rotate_right(&shifted);

        double correlation = fabs(bitseq_correlation(seq, &shifted));

        if (correlation > max_sidelobe)
            max_sidelobe = correlation;
    }

    bool result = peak == 1.0 && max_sidelobe <= threshold;

    printf("\nAutocorrelation properties:\n");
    printf("Peak: %.6f\n", peak);
    printf("Maximum sidelobe: %.6f\n", max_sidelobe);
    printf("Threshold: %.6f\n", threshold);
    printf("Result: %s\n", result ? "YES" : "NO");

    bitseq_free(&shifted);

    return result;
}

size_t find_sync_position(const double* received_signal, const BitSequence* gold_seq, size_t samples_per_bit, size_t max_shift)
{
    size_t best_position = 0;
    double best_correlation = -INFINITY;

    for (size_t position = 0; position <= max_shift; position++)
    {
        double correlation = 0;

        for (size_t i = 0; i < gold_seq->bit_count; i++)
        {
            int reference = bitseq_get(gold_seq, i) ? 1 : -1;
            size_t start = position + i * samples_per_bit;

            for (size_t j = 0; j < samples_per_bit; j++)
            {
                correlation += reference * received_signal[start + j];
            }
        }

        if (correlation > best_correlation)
        {
            best_correlation = correlation;
            best_position = position;
        }
    }

    return best_position;
}
