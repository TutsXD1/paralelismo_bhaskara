/*------------------------------------------------------------------------------
Programação Paralela
Aluno: Arthur Lignelli
Professor: Rodrigo 
Data: 2 semestre 2025
Objetivo: Implementar o cálculo das raízes de várias equações do 2º grau
utilizando a fórmula de Bhaskara, paralelizando o processo com OpenMP e usando 
sections para um melhor tempo deexecução.
------------------------------------------------------------------------------*/
// SEMPRE precisa de uma Thread 0 para controlar as outras threads (região parlalela)
// Critical: aceita for, while, ...
// Atomic: só aceita operações simples (soma, subtração, ...)

#include <iostream>
#include <string>
#include <vector>
#include <chrono>
#include <thread>
#include <omp.h>
#include <cmath>
#include <random>

int main() 
{
    int N;
    std::cout << "Digite o numero de equacoes do segundo grau a serem resolvidas: ";
    std::cin >> N;
    std::vector<double> a(N), b(N), c(N);
    std::random_device rd; // Obtém uma semente aleatória
    std::mt19937 gen(rd()); // Inicializa o gerador de números aleatórios
    std::uniform_int_distribution<> dis(-20, 20); // Define o intervalo [-20, 20] para os coeficientes

    for (int i = 0; i < N; ++i) 
    {
    
        b[i] = dis(gen);
        c[i] = dis(gen);
        // Garante que 'a' não seja zero e alterna entre 1 e -1 para teste inicial
        if (i % 2 == 0) 
        {
            a[i] = 1;
        }
        else 
        {
            a[i] = -1;
        }
    }

    double soma_total = 0.0;

    auto start = std::chrono::high_resolution_clock::now();

    #pragma omp parallel
    {
        double soma_local = 0.0; // Variável local para cada thread
        #pragma omp for
        for (int i = 0; i < N; ++i)
        {
        #pragma section
        double quatroac = 4 * a[i] * c[i];
        #pragma section
        double b2 = b[i] * b[i];
        #pragma section
        double delta = b2 - quatroac;
            if (delta >= 0)
            {
                double raiz1 = (-b[i] + std::sqrt(delta)) / (2 * a[i]);
                double raiz2 = (-b[i] - std::sqrt(delta)) / (2 * a[i]);
                soma_local += (raiz1 + raiz2); // Acumula na variável local
                #pragma omp critical
                std::cout << "Equacao " << i + 1 << ": " << a[i] << "x^2 + " << b[i] << "x + " << c[i] 
                          << " = 0 | Tem as raizes: " << raiz1 << " e " << raiz2 << std::endl;
            }
        }
        #pragma omp atomic
        soma_total += soma_local; // Atualiza a soma total de forma atômica
    }

    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;
    double time = elapsed.count();

    std::cout << "Soma das raizes reais: " << soma_total << std::endl;
    std::cout << "Tempo de execucao: " << time << " segundos" << std::endl; 
    return 0;
}
