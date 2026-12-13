#include "gold.h"

void polynomial_free(GoldPolynomial* poly)
{
    bitseq_free(&poly->feedback_mask);
}

// Выполнение одного такта регистра
bool register_step(const GoldPolynomial* poly, BitSequence* state)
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
BitSequence generate_sequence(const GoldPolynomial* poly, const BitSequence* initial_state, size_t bit_count)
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
BitSequence generate_gold(const GoldPolynomial* poly_x, const GoldPolynomial* poly_y, const BitSequence* initial_x,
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
