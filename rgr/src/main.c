#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <gsl/gsl_randist.h>

#include "bit_sequence.h"
#include "correlation.h"
#include "crc.h"
#include "gold.h"
#include "plot.h"
#include "signal_samples.h"
#include "spectrum.h"

int main(void)
{
    // 1) Ввод имени и фамилии латиницей
    char name[256];

    printf("Enter name: ");

    if (scanf("%255[^\n]", name) != 1)
        return 1;

    size_t length = strcspn(name, "\r\n");

    if (length == 0 || length == sizeof(name) - 1)
        return 1;

    // 2) Кодирование ASCII и построение графика
    BitSequence data = bitseq_create(length * 8);

    for (size_t i = 0; i < length; i++)
    {
        unsigned char byte = (unsigned char)name[i];

        if (byte > 127)
            byte = '?';

        data.data[i] = byte;
    }

    printf("ASCII data (%zu bits):\n", data.bit_count);
    bitseq_print(&data);

    plot_bit_sequence(&data, "ASCII data");

    // 3) Добавление CRC
    CrcPolynomial crc_poly = {0b11111011, 7};
    BitSequence crc = generate_crc(&crc_poly, &data);

    printf("CRC: ");
    bitseq_print(&crc);

    BitSequence data_with_crc = bitseq_concat(&data, &crc);

    // 4) Добавление кода Голда перед данными и CRC
    uint8_t x = 5;
    uint8_t y = 5 + 7;

    size_t m = 5;

    GoldPolynomial poly_x = {0};
    poly_x.feedback_mask = bitseq_create(m);
    poly_x.feedback_mask.data[0] = 0b01001 << (sizeof(uint8_t) * 8 - m); // 01001 (xor x2 и x5)

    GoldPolynomial poly_y = {0};
    poly_y.feedback_mask = bitseq_create(m);
    poly_y.feedback_mask.data[0] = 0b01001 << (sizeof(uint8_t) * 8 - m); // 01001 (xor y2 и y5)

    BitSequence initial_x = bitseq_create(m);
    initial_x.data[0] = x << (sizeof(uint8_t) * 8 - m);

    BitSequence initial_y = bitseq_create(m);
    initial_y.data[0] = y << (sizeof(uint8_t) * 8 - m);

    BitSequence gold_seq = generate_gold(&poly_x, &poly_y, &initial_x, &initial_y, ((size_t)1 << m) - 1);
    BitSequence frame = bitseq_concat(&gold_seq, &data_with_crc);

    printf("Gold sequence (%zu bits):\n", gold_seq.bit_count);
    bitseq_print(&gold_seq);
    printf("Frame (%zu bits):\n", frame.bit_count);
    bitseq_print(&frame);

    plot_bit_sequence(&frame, "Frame");

    // 5) Преобразование кадра во временные отсчёты
    size_t N = 10;
    size_t sample_count = N * frame.bit_count;
    uint8_t* samples = generate_samples(&frame, N);

    printf("Samples: %zu (%zu per bit)\n", sample_count, N);
    plot_samples(samples, sample_count, "Transmitted signal");

    // 6) Вставка отсчётов в нулевой массив со сдвигом
    long shift;

    printf("Enter signal shift (0..%zu samples): ", sample_count);

    bool valid_shift = scanf("%ld", &shift) == 1 && shift >= 0 && (size_t)shift <= sample_count;

    if (!valid_shift)
    {
        fprintf(stderr, "Invalid shift. Enter 0 to %zu.\n", sample_count);
        return 1;
    }

    size_t signal_length = 2 * sample_count;
    uint8_t* signal = calloc(signal_length, sizeof(uint8_t));

    for (size_t i = 0; i < sample_count; i++)
    {
        signal[(size_t)shift + i] = samples[i];
    }

    printf("Signal: %zu samples, shift: %ld\n", signal_length, shift);
    plot_samples(signal, signal_length, "Signal with shift");

    // 7) Добавление гауссовского шума к принятому сигналу
    float sigma;

    printf("Enter noise standard deviation: ");

    if (scanf("%f", &sigma) != 1 || !isfinite(sigma) || sigma < 0)
    {
        fputs("Enter a non-negative standard deviation.\n", stderr);
        return 1;
    }

    gsl_rng* generator = gsl_rng_alloc(gsl_rng_mt19937);
    gsl_rng_set(generator, (unsigned long)time(NULL));

    double* noise = malloc(signal_length * sizeof(double));
    double* received_signal = malloc(signal_length * sizeof(double));

    for (size_t i = 0; i < signal_length; i++)
    {
        noise[i] = gsl_ran_gaussian(generator, sigma);
        received_signal[i] = signal[i] + noise[i];
    }

    plot_signal(received_signal, signal_length, "Received signal");

    // 8) Поиск начала синхропоследовательности и удаление лишних отсчётов
    size_t sync_position = find_sync_position(received_signal, &gold_seq, N, signal_length - sample_count);

    printf("Synchronization starts at sample: %zu\n", sync_position);
    printf("Actual synchronization starts at sample: %ld\n", shift);

    signal_length -= sync_position;
    memmove(received_signal, received_signal + sync_position, signal_length * sizeof(double));

    printf("Samples after synchronization: %zu\n", signal_length);

    plot_signal(received_signal, signal_length, "Received signal after synchronization");

    // 9) Восстановление битов по временным отсчётам
    BitSequence received_bits = demodulate_bits(received_signal, N, frame.bit_count);

    // 10) Удаление последовательности Голда из принятого кадра
    BitSequence received_data_with_crc = bitseq_create(received_bits.bit_count - gold_seq.bit_count);

    for (size_t i = 0; i < received_data_with_crc.bit_count; i++)
    {
        bitseq_set(&received_data_with_crc, i, bitseq_get(&received_bits, gold_seq.bit_count + i));
    }

    // 11) Проверка CRC принятого блока
    printf("Original data with CRC (%zu bits):\n", data_with_crc.bit_count);
    bitseq_print(&data_with_crc);

    uint8_t received_remainder = crc_remainder(&crc_poly, &received_data_with_crc);
    printf("CRC error detected: %s\n", received_remainder != 0 ? "YES" : "NO");

    printf("Received data with CRC (%zu bits):\n", received_data_with_crc.bit_count);
    
    for (size_t i = 0; i < received_data_with_crc.bit_count; i++)
    {
        bool bit = bitseq_get(&received_data_with_crc, i);
        
        if (bit == bitseq_get(&data_with_crc, i))
            printf("\x1b[32m%d\x1b[0m", bit);
        else
            printf("\x1b[31m%d\x1b[0m", bit);
    }
    printf("\n");

    printf("Original and received match: %s\n", bitseq_equal(&data_with_crc, &received_data_with_crc) ? "YES" : "NO");

    // 12) Декодирование принятого имени без поля CRC
    size_t received_data_bits = received_data_with_crc.bit_count - crc_poly.degree;
    size_t received_length = received_data_bits / 8;

    printf("Received name: ");

    for (size_t i = 0; i < received_length; i++)
    {
        uint8_t byte = received_data_with_crc.data[i];
        char character = byte >= 32 && byte <= 126 ? (char)byte : '?';

        if (byte == data.data[i])
            printf("\x1b[32m%c\x1b[0m", character);
        else
            printf("\x1b[31m%c\x1b[0m", character);
    }
    printf("\n");

    // 13) Спектры переданного и принятого сигналов для N/2, N и 2N
    size_t samples_per_symbol[] = {N / 2, N, 2 * N};
    Spectrum transmitted_spectra[3];
    Spectrum received_spectra[3];

    for (size_t i = 0; i < 3; i++)
    {
        size_t symbol_length = samples_per_symbol[i];
        size_t frame_length = frame.bit_count * symbol_length;
        size_t spectrum_length = 2 * frame_length;
        size_t signal_shift = (size_t)shift * symbol_length / N;

        uint8_t* frame_samples = generate_samples(&frame, symbol_length);
        double* transmitted = calloc(spectrum_length, sizeof(double));
        double* received = malloc(spectrum_length * sizeof(double));

        for (size_t j = 0; j < frame_length; j++)
        {
            transmitted[signal_shift + j] = frame_samples[j];
        }

        for (size_t j = 0; j < spectrum_length; j++)
        {
            double noise_sample = symbol_length == N ? noise[j] : gsl_ran_gaussian(generator, sigma);
            received[j] = transmitted[j] + noise_sample;
        }

        transmitted_spectra[i] = calculate_spectrum(transmitted, spectrum_length);
        received_spectra[i] = calculate_spectrum(received, spectrum_length);

        free(received);
        free(transmitted);
        free(frame_samples);
    }

    plot_spectra(transmitted_spectra, received_spectra, samples_per_symbol);

    for (size_t i = 0; i < 3; i++)
    {
        free(transmitted_spectra[i].amplitudes);
        free(received_spectra[i].amplitudes);
    }

    // 13.5) Зависимость BER и BLER от уровня шума
    enum { noise_points = 41 };
    size_t experiment_lengths[] = {2, 10, 100};
    size_t frame_trials = 350;
    double noise_levels[noise_points];
    double ber[3][noise_points];
    double bler[3][noise_points];

    for (size_t i = 0; i < noise_points; i++)
    {
        noise_levels[i] = i / 10.0;
    }

    printf("Calculating BER and BLER (%zu frames per point)...\n", frame_trials);

    for (size_t i = 0; i < 3; i++)
    {
        size_t symbol_length = experiment_lengths[i];
        double threshold = symbol_length / 2.0;

        for (size_t j = 0; j < noise_points; j++)
        {
            double noise_sigma = noise_levels[j];
            size_t bit_errors = 0;
            size_t block_errors = 0;

            for (size_t trial = 0; trial < frame_trials; trial++)
            {
                size_t errors = 0;

                for (size_t k = 0; k < data.bit_count; k++)
                {
                    bool bit = bitseq_get(&data, k);
                    double sum = 0;

                    for (size_t sample = 0; sample < symbol_length; sample++)
                    {
                        double noisy_sample = bit + gsl_ran_gaussian(generator, noise_sigma);
                        sum += noisy_sample;
                    }

                    if ((sum >= threshold) != bit)
                        errors++;
                }

                bit_errors += errors;

                if (errors != 0)
                    block_errors++;
            }

            ber[i][j] = (double)bit_errors / (frame_trials * data.bit_count);
            bler[i][j] = (double)block_errors / frame_trials;
        }
    }

    const double* bit_error_rates[] = {ber[0], ber[1], ber[2]};
    const double* block_error_rates[] = {bler[0], bler[1], bler[2]};
    plot_error_rates(noise_levels, noise_points, experiment_lengths, bit_error_rates, block_error_rates);

    gsl_rng_free(generator);

    bitseq_free(&received_data_with_crc);
    bitseq_free(&received_bits);
    free(received_signal);
    free(noise);
    free(signal);
    free(samples);

    polynomial_free(&poly_x);
    polynomial_free(&poly_y);
    bitseq_free(&initial_x);
    bitseq_free(&initial_y);
    bitseq_free(&frame);
    bitseq_free(&gold_seq);
    bitseq_free(&data_with_crc);
    bitseq_free(&crc);
    bitseq_free(&data);

    return 0;
}
