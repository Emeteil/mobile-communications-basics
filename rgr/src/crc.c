#include <stdio.h>
#include <stdlib.h>

#include "crc.h"

typedef CrcPolynomial Polynomial;

// Деление по модулю 2. После последнего бита остаётся только остаток.
uint8_t crc_remainder(const Polynomial* poly, const BitSequence* packet)
{
    unsigned remainder = 0;
    unsigned high_bit = 1u << poly->degree;

    for (size_t i = 0; i < packet->bit_count; i++)
    {
        remainder = (remainder << 1) | bitseq_get(packet, i);

        if (remainder & high_bit)
            remainder ^= poly->mask;
    }

    return (uint8_t)remainder;
}

void print_crc(uint8_t crc, size_t length)
{
    for (size_t i = length; i > 0; i--)
        printf("%u", ((unsigned)crc >> (i - 1)) & 1u);

    puts("");
}

void print_receive_result(const Polynomial* poly, const BitSequence* packet)
{
    uint8_t remainder = crc_remainder(poly, packet);

    printf("Remainder: ");
    print_crc(remainder, poly->degree);
    printf("Error detected: %s\n", remainder != 0 ? "YES" : "NO");
}

BitSequence transmit_packet(const Polynomial* poly, size_t bit_count)
{
    BitSequence data = bitseq_create(bit_count);
    BitSequence packet = bitseq_create(bit_count + poly->degree);

    if (data.data == NULL || packet.data == NULL)
    {
        fputs("Unable to allocate the packet.\n", stderr);
        bitseq_free(&data);
        bitseq_free(&packet);
        return packet;
    }

    for (size_t i = 0; i < bit_count; i++)
    {
        bool bit = rand() > RAND_MAX / 2;
        bitseq_set(&data, i, bit);
        bitseq_set(&packet, i, bit);
    }

    // 3) Добавление CRC и проверка пакета на приёмной стороне
    uint8_t crc = crc_remainder(poly, &packet);

    for (size_t i = 0; i < poly->degree; i++)
    {
        bitseq_set(&packet, bit_count + i, (crc >> (poly->degree - 1 - i)) & 1u);
    }

    printf("\nData length: %zu\n", bit_count);
    printf("Data:\n");
    bitseq_print(&data);
    printf("CRC: ");
    print_crc(crc, poly->degree);

    printf("Packet length: %zu\n", packet.bit_count);
    printf("Packet without errors:\n");
    print_receive_result(poly, &packet);

    bitseq_flip(&packet, 0);
    printf("Packet with bit 0 flipped:\n");
    print_receive_result(poly, &packet);
    bitseq_flip(&packet, 0);

    bitseq_free(&data);

    return packet;
}

void check_single_bit_errors(const Polynomial* poly, BitSequence* packet)
{
    size_t detected = 0;

    for (size_t i = 0; i < packet->bit_count; i++)
    {
        bitseq_flip(packet, i);

        if (crc_remainder(poly, packet) != 0)
            detected++;

        bitseq_flip(packet, i);
    }

    printf("\nSingle-bit errors (bits 0..%zu):\n", packet->bit_count - 1);
    printf("Detected: %zu\n", detected);
    printf("Not detected: %zu\n", packet->bit_count - detected);
}

BitSequence generate_crc(const CrcPolynomial* poly, const BitSequence* data)
{
    BitSequence padded_data = bitseq_create(data->bit_count + poly->degree);

    for (size_t i = 0; i < data->bit_count; i++)
    {
        bitseq_set(&padded_data, i, bitseq_get(data, i));
    }

    uint8_t remainder = crc_remainder(poly, &padded_data);
    bitseq_free(&padded_data);

    BitSequence crc = bitseq_create(poly->degree);

    for (size_t i = 0; i < crc.bit_count; i++)
    {
        bitseq_set(&crc, i, (remainder >> (crc.bit_count - 1 - i)) & 1u);
    }

    return crc;
}
