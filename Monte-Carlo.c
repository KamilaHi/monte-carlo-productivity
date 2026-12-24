#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>
#include <windows.h>

#define TRIALS 1000000
#define DISTRIBUTIONS 6
#define NUM_N_VALUES 6
#define PI 3.14159265358979323846

//Отдалённость дедлайна в днях
int N_values[NUM_N_VALUES] = { 2, 5, 10, 20, 50, 100 };

 //создаёт случайное в промежутке от 0 до 1 невключительно
double uniform_random() {
    return ((double)rand() + 1.0) / ((double)RAND_MAX + 2.0);
}

//Функция  рассчёта коэффициента нормирования C для нормального и бимодального распределения
// mu - матожидание, sigma - стандартное отклонение
double positive_normal_mean(double mu, double sigma) {
    double a = mu / sigma;

    double phi = exp(-a * a / 2.0) / sqrt(2.0 * PI);
    double PHI = 0.5 * (1.0 + erf(a / sqrt(2.0)));

    return mu * PHI + sigma * phi;
}

//Генерация стандартной нормальной случайной величины N(0, 1)
double normal_random() {
    //Выдаёт оставшееся значение с прошлого раза
    static int has_spare = 0;
    static double spare;

    if (has_spare) {
        has_spare = 0;
        return spare;
    }

    double u1, u2;

    //u1 не должно равняться 0, иначе логарифм неопределен, но благодаря невключительному промежутку 0 не достигается
    u1 = uniform_random();
    u2 = uniform_random();

    //Преобразование Бокса-Мюллера (обе формулы, т к так эффективнее)
    double r = sqrt(-2.0 * log(u1));
    double angle = 2.0 * PI * u2;
    double norm1 = r * cos(angle);
    double norm2 = r * sin(angle);

    spare = norm2;
    has_spare = 1;

    return norm1;
}

//Генерация неотрицательной нормальной продуктивности
double generate_normal(int N) {
    double mu = 1.0 / N;
    double sigma = 0.5 / N;

    double norm = normal_random();
    //Генерация продуктивности с матожиданием 1/N  
    double x = mu + sigma * norm;
    //Не позволяет работе стать отрицательной
    if (x < 0.0) {
        x = 0.0;
    }
    //Нормировка среднего для сохранения матожидания, коэффициент C высчитывается по отдельной функции
    double C = mu / positive_normal_mean(mu, sigma);

    return C * x;
}

//Равномерное распределение
double generate_uniform(int N) {
    return (2.0 / N) * uniform_random();
}

//Экспоненциальное распределение
double generate_exponential(int N) {
    double u = uniform_random();

    return -log(1.0 - u) / N;
}

//Логнормальное рапсределение
double generate_lognormal(int N) {
    double sigma = 0.5;
    double mu = log(1.0 / N) - sigma * sigma / 2.0;

    double x = normal_random();

    return exp(mu + sigma * x);
}

//Распределение Парето
double generate_pareto(int N) {
    double alpha = 2.0;
    double xmin = 1.0 / (2.0 * N);

    double u = uniform_random();

    return xmin / pow(1.0 - u, 1.0 / alpha);
}

//Бимодальное распределение
double generate_bimodal(int N) {
    double m1 = 0.5 / N;
    double m2 = 1.5 / N;
    double sigma = 0.1 / N;

    double mu;

    //Выбор состояния: низкая или высокая продуктивность
    if (uniform_random() < 0.5) {
        mu = m1;
    }
    else {
        mu = m2;
    }

    double x = mu + sigma * normal_random();

    //Отрицательная работа недопустима
    if (x < 0.0) {
        x = 0.0;
    }

    //Нормирование в зависимости от mu
    double expected1 = positive_normal_mean(m1, sigma);
    double expected2 = positive_normal_mean(m2, sigma);

    double expected = 0.5 * expected1 + 0.5 * expected2;

    double C = (1.0 / N) / expected;

    return C * x;
}





double generate_productivity(int N, int distribution) {
    switch (distribution) {
    case 0:
        return generate_normal(N);

    case 1:
        return generate_uniform(N);

    case 2:
        return generate_exponential(N);

    case 3:
        return generate_lognormal(N);

    case 4:
        return generate_pareto(N);

    case 5:
        return generate_bimodal(N);

    default:
        return 0.0; //выбор распределения
    }
}

int simulate_student(int N, int distribution) {
    double total = 0.0; // суммарная выполненная работа на данный момент

    for (int day = 0; day < N; day++) {
        total += generate_productivity(N, distribution); // подсчёт работы за все дни
    }
    return total >= 1.0; //проверяет успешность выполнения работы
}
double monte_carlo(int N, int distribution) {
    int successes = 0;

    for (int i = 0; i < TRIALS; i++) {
        successes += simulate_student(N, distribution);
    }

    return (double)successes/TRIALS;
}

int main() {
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    //Инициализация генератора случайных чисел
    srand((unsigned int)time(NULL));

    const char* distribution_names[DISTRIBUTIONS] = {
        "Нормальное",
        "Равномерное",
        "Экспоненциальное",
        "Логнормальное",
        "Парето",
        "Бимодальное"
    };

    printf("Симуляция Монте-Карло\n\n");

    printf("%-15s", "N");
    for (int d = 0; d < DISTRIBUTIONS; d++) {
        printf("%-25s", distribution_names[d]);
    }
    printf("\n");

    for (int i = 0; i < NUM_N_VALUES; i++) {
        int N = N_values[i];

        printf("%-15d", N);

        for (int d = 0; d < DISTRIBUTIONS; d++) {
            double probability = monte_carlo(N, d);

            printf("%-15.6f", probability);
        }

        printf("\n");
    }

    return 0;
}