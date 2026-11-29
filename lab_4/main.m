clear;
clc;

shift_and_normalize = false;

m = 5;
N = 2^m - 1;

% 1) Генерация кода Голда
x = [0 0 1 0 1];
y = [0 1 1 0 0];

gold1 = zeros(1, N);

for i = 1:N
    gold1(i) = xor(x(5), y(5));

    x = [xor(x(4), x(5)), x(1:4)];
    y = [xor(y(2), y(5)), y(1:4)];
end

% 2) Вывод кода Голда
disp('Gold sequence 1:');
disp(gold1);

% 3) Автокорреляция
a = 2 * gold1 - 1;

[acf, acf_lags] = autocorr(a, 'NumLags', N - 1);

acf = acf(:).';

if shift_and_normalize
    acf = [1, ...
        (acf(2:N) + acf(N:-1:2)) * var(a, 1) + mean(a)^2, ...
        1];

    acf_lags = 0:N;
end

disp('Autocorrelation:');
disp([acf_lags(:), acf(:)]);

% 4) Генерация второго кода Голда
x = [0 0 1 1 0];
y = [0 0 1 1 1];

gold2 = zeros(1, N);

for i = 1:N
    gold2(i) = xor(x(5), y(5));

    x = [xor(x(4), x(5)), x(1:4)];
    y = [xor(y(2), y(5)), y(1:4)];
end

disp('Gold sequence 2:');
disp(gold2);

% 5) Взаимная корреляция
b = 2 * gold2 - 1;

[ccf, ccf_lags] = xcorr(a, b, 'coeff');

if shift_and_normalize
    ccf = [ccf(N), ...
        ccf(N+1:end) + ccf(1:N-1), ...
        ccf(N)];

    ccf_lags = 0:N;
end

disp('Cross-correlation:');
disp([ccf_lags(:), ccf(:)]);

% 6) График автокорреляции
figure;
stem(acf_lags, acf);
grid on;

xlabel('Lag');
ylabel('Autocorrelation');
title('Gold sequence autocorrelation');