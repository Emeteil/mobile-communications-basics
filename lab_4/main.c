#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <math.h>

#include "bit_sequence.h"

typedef struct
{
    BitSequence feedback_mask;
} Polynomial;

void polynomial_free(Polynomial* poly)
{
    bitseq_free(&poly->feedback_mask);
}

void bitseq_shift_right(BitSequence* seq)
{
    for (size_t i = seq->bit_count - 1; i > 0; i--)
    {
        bitseq_set(seq, i, bitseq_get(seq, i - 1));
    }

    bitseq_set(seq, 0, false);
}

void bitseq_rotate_right(BitSequence* seq)
{
    bool last_bit = bitseq_get(seq, seq->bit_count - 1);

    bitseq_shift_right(seq);

    bitseq_set(seq, 0, last_bit);
}

// Выполнение одного такта регистра
bool register_step(const Polynomial* poly, BitSequence* state)
{
    size_t n = state->bit_count;

    bool output = bitseq_get(state, n - 1);

    bool feedback = false;
    for (size_t i = 0; i < n; i++)
    {
        if (bitseq_get(&poly->feedback_mask, i))
            feedback ^= bitseq_get(state, i);
    }

    bitseq_shift_right(state);
    bitseq_set(state, 0, feedback);

    return output;
}

// Генерация M-последовательности
BitSequence generate_sequence(const Polynomial* poly, const BitSequence* initial_state, size_t bit_count)
{
    BitSequence state = bitseq_copy(initial_state);

    BitSequence seq = bitseq_create(bit_count);

    for (size_t i = 0; i < bit_count; i++)
    {
        bool bit = register_step(poly, &state);
        bitseq_set(&seq, i, bit);
    }

    bitseq_free(&state);

    return seq;
}

// Генерация кода Голда
BitSequence generate_gold(const Polynomial* poly_x, const Polynomial* poly_y, const BitSequence* initial_x,
    const BitSequence* initial_y,
    size_t bit_count)
{
    BitSequence seq_x = generate_sequence(poly_x, initial_x, bit_count);
    BitSequence seq_y = generate_sequence(poly_y, initial_y, bit_count);

    BitSequence gold_seq = bitseq_create(bit_count);

    for (size_t i = 0; i < bit_count; i++)
    {
        bool bit_x = bitseq_get(&seq_x, i);
        bool bit_y = bitseq_get(&seq_y, i);
        bitseq_set(&gold_seq, i, bit_x ^ bit_y);
    }

    bitseq_free(&seq_x);
    bitseq_free(&seq_y);

    return gold_seq;
}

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

int main()
{
    // 1) Генерация кода Голда для x = 5 и y = 5 + 7
    uint8_t x = 5;
    uint8_t y = 5 + 7;

    size_t m = 5;
    
    Polynomial poly_x = {0};
    poly_x.feedback_mask = bitseq_create(m);
    poly_x.feedback_mask.data[0] = 0b00011 << (sizeof(uint8_t) * 8 - m); // 00011 (xor x4 и x5)

    Polynomial poly_y = {0};
    poly_y.feedback_mask = bitseq_create(m);
    poly_y.feedback_mask.data[0] = 0b01001 << (sizeof(uint8_t) * 8 - m); // 01001 (xor x2 и x5)

    BitSequence initial_x = bitseq_create(m);
    initial_x.data[0] = x << (sizeof(uint8_t) * 8 - m);

    BitSequence initial_y = bitseq_create(m);
    initial_y.data[0] = y << (sizeof(uint8_t) * 8 - m);

    BitSequence gold_seq = generate_gold(&poly_x, &poly_y, &initial_x, &initial_y, ((size_t)1 << m) - 1);

    // 2) Вывод кода Голда
    printf("Gold sequence:\n");
    bitseq_print(&gold_seq);

    // 3) Вычисление и вывод автокорреляционной функции
    printf("\nAutocorrelation:\n");
    print_autocorrelation_table(&gold_seq);

    // 4) Генерация кода Голда для x = x + 1 и y = y - 5
    x = x + 1;
    y = y - 5;

    initial_x.data[0] = x << (sizeof(uint8_t) * 8 - m);
    initial_y.data[0] = y << (sizeof(uint8_t) * 8 - m);

    BitSequence gold_seq2 = generate_gold(&poly_x, &poly_y, &initial_x, &initial_y, ((size_t)1 << m) - 1);

    printf("\nGold sequence 2:\n");
    bitseq_print(&gold_seq2);

    // 5) Вычисление и вывод взаимной корреляционной функции
    printf("\nCross-correlation:\n");
    print_crosscorrelation_table(&gold_seq, &gold_seq2);

    // 6) Проверка баланса, цикличности и корреляционных свойств
    printf("\nGold sequence 1 properties:\n");
    check_balance(&gold_seq);
    check_runs(&gold_seq);
    check_autocorrelation(&gold_seq, 9.0 / 31.0);

    printf("\nGold sequence 2 properties:\n");
    check_balance(&gold_seq2);
    check_runs(&gold_seq2);
    check_autocorrelation(&gold_seq2, 9.0 / 31.0);

    // p_max = (1+2^((5+1)/2))/32 = 9/31

    polynomial_free(&poly_x);
    polynomial_free(&poly_y);
    bitseq_free(&initial_x);
    bitseq_free(&initial_y);
    bitseq_free(&gold_seq);
    bitseq_free(&gold_seq2);

    return 0;
}