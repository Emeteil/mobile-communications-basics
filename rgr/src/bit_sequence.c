#include "bit_sequence.h"
#include <stdlib.h>
#include <stdio.h>

size_t bits_to_bytes(size_t bit_count)
{
    return bit_count / 8 + (bit_count % 8 != 0);
}

BitSequence bitseq_create(size_t bit_count)
{
    BitSequence seq = {0};

    if (bit_count == 0)
        return seq;

    seq.data = (uint8_t*)calloc(
        bits_to_bytes(bit_count),
        sizeof(uint8_t)
    );

    if (seq.data == NULL)
        return seq;

    seq.bit_count = bit_count;

    return seq;
}

int bitseq_get(const BitSequence* seq, size_t index)
{
    if (seq == NULL || seq->data == NULL ||
        index >= seq->bit_count)
        return -1;

    size_t byte_index = index / 8;
    size_t bit_index = 7 - (index % 8);

    return (seq->data[byte_index] >> bit_index) & 1u;
}

bool bitseq_set(BitSequence* seq, size_t index, bool value)
{
    if (seq == NULL || seq->data == NULL ||
        index >= seq->bit_count)
        return false;

    size_t byte_index = index / 8;
    size_t bit_index = 7 - (index % 8);

    uint8_t mask = (uint8_t)(1u << bit_index);

    if (value)
        seq->data[byte_index] |= mask;
    else
        seq->data[byte_index] &= (uint8_t)~mask;

    return true;
}

BitSequence bitseq_copy(const BitSequence* seq)
{
    if (seq == NULL || seq->data == NULL)
        return (BitSequence){0};

    BitSequence copy = bitseq_create(seq->bit_count);

    if (copy.data == NULL)
        return copy;

    for (size_t i = 0; i < seq->bit_count; i++)
    {
        bitseq_set(&copy, i, bitseq_get(seq, i));
    }

    return copy;
}

void bitseq_print(const BitSequence* seq)
{
    if (seq == NULL)
        return;

    for (size_t i = 0; i < seq->bit_count; i++)
        printf("%d", bitseq_get(seq, i));

    puts("");
}

void bitseq_free(BitSequence* seq)
{
    if (seq == NULL)
        return;

    free(seq->data);

    seq->data = NULL;
    seq->bit_count = 0;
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

void bitseq_flip(BitSequence* seq, size_t index)
{
    bitseq_set(seq, index, !bitseq_get(seq, index));
}

BitSequence bitseq_concat(const BitSequence* a, const BitSequence* b)
{
    if (a->bit_count > SIZE_MAX - b->bit_count)
        return (BitSequence){0};

    BitSequence seq = bitseq_create(a->bit_count + b->bit_count);

    for (size_t i = 0; i < a->bit_count; i++)
    {
        bitseq_set(&seq, i, bitseq_get(a, i));
    }

    for (size_t i = 0; i < b->bit_count; i++)
    {
        bitseq_set(&seq, a->bit_count + i, bitseq_get(b, i));
    }

    return seq;
}

bool bitseq_equal(const BitSequence* a, const BitSequence* b)
{
    if (a->bit_count != b->bit_count)
        return false;

    for (size_t i = 0; i < a->bit_count; i++)
    {
        if (bitseq_get(a, i) != bitseq_get(b, i))
            return false;
    }

    return true;
}
