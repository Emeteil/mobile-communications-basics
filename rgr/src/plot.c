#ifndef _WIN32
#define _POSIX_C_SOURCE 200809L
#endif

#include <stdio.h>

#include "plot.h"

static void plot_values(const BitSequence* sequence, const uint8_t* samples,
    const double* signal, size_t count, const char* title, const char* horizontal_label)
{
    const char command[] =
#ifdef _WIN32
        "python -c \""
#else
        "python3 -c \""
#endif
        "import sys; "
        "from matplotlib import pyplot; "
        "title = sys.stdin.readline().rstrip(); "
        "horizontal_label = sys.stdin.readline().rstrip(); "
        "binary = sys.stdin.readline().strip() == '1'; "
        "values = [float(value) for value in sys.stdin.read().split()]; "
        "figure, axes = pyplot.subplots(figsize=(12, 3), layout='constrained'); "
        "axes.stairs(values, baseline=None); "
        "axes.set(title=title, xlabel=horizontal_label, ylabel='Value', xlim=(0, len(values))); "
        "axes.set_yticks([0, 1]) if binary else None; "
        "axes.grid(axis='y', alpha=0.3); "
        "pyplot.show(block=True)\"";

#ifdef _WIN32
    FILE* process = _popen(command, "w");
#else
    FILE* process = popen(command, "w");
#endif

    if (process == NULL)
        return;

    fprintf(process, "%s\n%s\n%d\n", title, horizontal_label, signal == NULL);

    for (size_t i = 0; i < count; i++)
    {
        if (signal != NULL)
            fprintf(process, "%.17g ", signal[i]);
        else
            fprintf(process, "%d ", sequence != NULL ? bitseq_get(sequence, i) : samples[i]);
    }

#ifdef _WIN32
    _pclose(process);
#else
    pclose(process);
#endif
}

void plot_bit_sequence(const BitSequence* sequence, const char* title)
{
    plot_values(sequence, NULL, NULL, sequence->bit_count, title, "Bit index");
}

void plot_samples(const uint8_t* samples, size_t count, const char* title)
{
    plot_values(NULL, samples, NULL, count, title, "Sample index");
}

void plot_signal(const double* signal, size_t count, const char* title)
{
    plot_values(NULL, NULL, signal, count, title, "Sample index");
}

void plot_spectra(const Spectrum* transmitted, const Spectrum* received, const size_t* samples_per_symbol)
{
    const char command[] =
#ifdef _WIN32
        "python -c \""
#else
        "python3 -c \""
#endif
        "import sys; "
        "from matplotlib import pyplot; "
        "labels = sys.stdin.readline().split(); "
        "spectra = [list(map(float, line.split())) for line in sys.stdin]; "
        "figure, axes = pyplot.subplots(2, 1, figsize=(12, 7), sharex=True, sharey=True, layout='constrained'); "
        "titles = ['Transmitted signal', 'Received signal']; "
        "[axes[group].plot([k / (2 * (len(values) - 1)) for k in range(len(values))], "
        "values, label=labels[i] + ' samples per symbol') "
        "for group in range(2) for i, values in enumerate(spectra[group * 3:group * 3 + 3])]; "
        "[axis.set(title=title, ylabel='Amplitude', xlim=(0, 0.5)) for axis, title in zip(axes, titles)]; "
        "[axis.legend() for axis in axes]; "
        "[axis.grid(alpha=0.3) for axis in axes]; "
        "axes[1].set_xlabel('Frequency (cycles per sample)'); "
        "pyplot.show(block=True)\"";

#ifdef _WIN32
    FILE* process = _popen(command, "w");
#else
    FILE* process = popen(command, "w");
#endif

    if (process == NULL)
        return;

    fprintf(process, "%zu %zu %zu\n", samples_per_symbol[0], samples_per_symbol[1], samples_per_symbol[2]);

    const Spectrum* spectra[] = {transmitted, received};

    for (size_t i = 0; i < 2; i++)
    {
        for (size_t j = 0; j < 3; j++)
        {
            for (size_t k = 0; k < spectra[i][j].bin_count; k++)
            {
                fprintf(process, "%.17g ", spectra[i][j].amplitudes[k]);
            }

            fputc('\n', process);
        }
    }

#ifdef _WIN32
    _pclose(process);
#else
    pclose(process);
#endif
}

void plot_error_rates(const double* noise_levels, size_t count, const size_t* samples_per_symbol,
    const double* const* ber, const double* const* bler)
{
    const char command[] =
#ifdef _WIN32
        "python -c \""
#else
        "python3 -c \""
#endif
        "import sys; "
        "from matplotlib import pyplot; "
        "lengths = sys.stdin.readline().split(); "
        "sigma = list(map(float, sys.stdin.readline().split())); "
        "rates = [[float(value) or float('nan') for value in line.split()] for line in sys.stdin]; "
        "figure, axes = pyplot.subplots(figsize=(11, 6), layout='constrained'); "
        "[axes.semilogy(sigma, values, '-' if i % 2 == 0 else '--', "
        "color='C' + str(i // 2), marker='.', "
        "label=('BER' if i % 2 == 0 else 'BLER') + ', N=' + lengths[i // 2]) "
        "for i, values in enumerate(rates)]; "
        "offsets = (4, -7, -7, -13, 4, -19); "
        "[axes.annotate(f'{y:.2f}', (x, y), xytext=(0, offsets[i]), textcoords='offset points', "
        "ha='center', va='center', fontsize=5, alpha=0.4, color='C' + str(i // 2)) "
        "for i, values in enumerate(rates) for x, y in zip(sigma, values) if y > 0]; "
        "axes.set(title='BER, BLER / noise', "
        "xlabel='Noise standard deviation (sigma)', ylabel='Error rate', xlim=(0, 4), ylim=(None, 1.1)); "
        "axes.grid(which='both', alpha=0.3); "
        "axes.legend(); "
        "pyplot.show(block=True)\"";

#ifdef _WIN32
    FILE* process = _popen(command, "w");
#else
    FILE* process = popen(command, "w");
#endif

    if (process == NULL)
        return;

    fprintf(process, "%zu %zu %zu\n", samples_per_symbol[0], samples_per_symbol[1], samples_per_symbol[2]);

    for (size_t i = 0; i < count; i++)
    {
        fprintf(process, "%.17g ", noise_levels[i]);
    }
    fputc('\n', process);

    for (size_t i = 0; i < 3; i++)
    {
        for (size_t j = 0; j < count; j++)
        {
            fprintf(process, "%.17g ", ber[i][j]);
        }
        fputc('\n', process);

        for (size_t j = 0; j < count; j++)
        {
            fprintf(process, "%.17g ", bler[i][j]);
        }
        fputc('\n', process);
    }

#ifdef _WIN32
    _pclose(process);
#else
    pclose(process);
#endif
}
