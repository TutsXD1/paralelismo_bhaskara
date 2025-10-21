/*------------------------------------------------------------------------------
Programação Paralela
Aluno: Arthur Lignelli
Professor: Rodrigo 
Data: 2 semestre 2025
Objetivo: Implementar o cálculo das raízes de várias equações do 2º grau
utilizando a fórmula de Bhaskara, sem o uso de paralelismo para uma análise inicial.
------------------------------------------------------------------------------*/

#include <iostream>
#include <string>
#include <vector>
#include <chrono>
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
    for (int i = 0; i < N; ++i) 
    {
        double delta = b[i] * b[i] - 4 * a[i] * c[i];
        if (delta >= 0) 
        {
            double raiz1 = (-b[i] + std::sqrt(delta)) / (2 * a[i]);
            double raiz2 = (-b[i] - std::sqrt(delta)) / (2 * a[i]);
            soma_total += (raiz1 + raiz2);
        }
    }
    auto end = std::chrono::high_resolution_clock::now();
    std::chrono::duration<double> elapsed = end - start;    
    std::cout << "Soma total das raizes: " << soma_total << std::endl;
    std::cout << "Tempo de execucao: " << elapsed.count() << " segundos" << std::endl;
return 0;
}