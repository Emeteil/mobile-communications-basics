#pragma once

#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

typedef struct
{
    uint8_t* data;
    size_t bit_count;
} BitSequence;

size_t bits_to_bytes(size_t bit_count);

BitSequence bitseq_create(size_t bit_count);

int bitseq_get(const BitSequence* seq, size_t index);

bool bitseq_set(BitSequence* seq, size_t index, bool value);

BitSequence bitseq_copy(const BitSequence* seq);

void bitseq_print(const BitSequence* seq);

void bitseq_free(BitSequence* seq);

void bitseq_shift_right(BitSequence* seq);

void bitseq_rotate_right(BitSequence* seq);

void bitseq_flip(BitSequence* seq, size_t index);

BitSequence bitseq_concat(const BitSequence* a, const BitSequence* b);

bool bitseq_equal(const BitSequence* a, const BitSequence* b);
