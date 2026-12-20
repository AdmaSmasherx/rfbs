/* Build: gcc -std=c11 -O2 main.c -lm -o filter
 * Generate input: ./filter --generate > input.txt
 * Run filter:    ./filter < input.txt > result.txt
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

enum { SAMPLES = 100, WINDOW = 5 };

static int generate(void)
{
    const double cycle = 2.0 * acos(-1.0);
    for (int k = 0; k < SAMPLES; ++k) {
        const double reference = sin(cycle * k / SAMPLES);
        double error = 0;
        if (k % 2 == 1)
            error = (k % 4 == 1) ? 0.30 : -0.30;
        printf("%.12f %.12f\n", reference, reference + error);
    }
    return ferror(stdout) ? 1 : 0;
}

int main(int argc, char **argv)
{
    if (argc == 2 && !strcmp(argv[1], "--generate"))
        return generate();
    if (argc != 1) {
        fprintf(stderr, "Usage: filter [--generate]\n");
        return 1;
    }

    double ring[WINDOW] = {0}, sum = 0, before = 0, after = 0;
    puts("sample reference input average");
    for (int k = 0; k < SAMPLES; ++k) {
        double reference, input;
        if (scanf("%lf%lf", &reference, &input) != 2 ||
            !isfinite(reference) || !isfinite(input)) {
            fprintf(stderr, "Invalid input at sample %d\n", k + 1);
            return 2;
        }
        const int slot = k % WINDOW;
        sum -= ring[slot];
        ring[slot] = input;
        sum += input;
        const int count = k < WINDOW ? k + 1 : WINDOW;
        const double result = sum / count;
        before += (input - reference) * (input - reference);
        after += (result - reference) * (result - reference);
        printf("%d %.9f %.9f %.9f\n", k + 1, reference, input, result);
    }
    fprintf(stderr, "RMSE input %.9f, result %.9f\n",
            sqrt(before / SAMPLES), sqrt(after / SAMPLES));
    return ferror(stdout) ? 1 : 0;
}
