/*------------------------------------------------------------------------------
Programação Paralela
Aluno: Arthur Lignelli
Professor: Rodrigo 
Data: 2 semestre 2025
Objetivo: Implementar o cálculo das raízes de várias equações do 2º grau
utilizando a fórmula de Bhaskara, paralelizando o processo com OpenMP e fazendo 
comparações.
------------------------------------------------------------------------------*/
// Importa bibliotecas necessárias para entrada/saída (iostream),
// vetores dinâmicos (vector), geração de números aleatórios (random),
// funções matemáticas como raiz quadrada (cmath), formatação de saída (iomanip)
// e funções e diretivas do OpenMP (omp.h).
#include <iostream>
#include <vector>
#include <random>
#include <cmath>
#include <iomanip>
#include <omp.h>

int main()
{
    int N; // Número de equações a serem resolvidas.
    std::cout << "Digite o numero de equacoes do segundo grau a serem resolvidas: ";
    
    // Validação da entrada: garante que N seja um inteiro positivo.
    if (!(std::cin >> N) || N <= 0) {
        std::cerr << "Entrada invalida. Informe um inteiro positivo.\n";
        return 1; // Encerra o programa com código de erro.
    }

    // Declara vetores para armazenar os coeficientes a, b, e c de N equações.
    std::vector<double> a(N), b(N), c(N);

    // Configuração do gerador de números aleatórios.
    std::random_device rd;  // Obtém uma "semente" (seed) do hardware.
    std::mt19937 gen(rd()); // Inicializa o motor de geração Mersenne Twister.
    // Define a distribuição: números inteiros uniformemente distribuídos entre -20 e 20.
    std::uniform_int_distribution<> dis(-20, 20);

    // Preenche os vetores com valores aleatórios.
    for (int i = 0; i < N; ++i)
    {
        b[i] = dis(gen); // 'b' aleatório.
        c[i] = dis(gen); // 'c' aleatório.
        
        // Garante que 'a' nunca seja zero para evitar divisão por zero
        // e garantir que seja sempre uma equação do 2º grau.
        // Alterna 'a' entre 1.0 e -1.0.
        a[i] = (i % 2 == 0) ? 1.0 : -1.0;
    }

    // --- Seção Sequencial ---
    // Esta seção calcula as raízes uma por uma, em uma única thread.
    // Serve como base de comparação (baseline) para o desempenho paralelo.
    double soma_sequencial = 0.0; // Acumulador para a soma de todas as raízes.
    double tInicio_seq = omp_get_wtime(); // Marca o tempo de início.

    for (int i = 0; i < N; ++i)
    {
        // Cálculo dos componentes da fórmula de Bhaskara.
        double b2 = b[i] * b[i];
        double quatroac = 4.0 * a[i] * c[i];
        double delta = b2 - quatroac;
        double dois_a = 2.0 * a[i];
        double raiz1 = 0.0, raiz2 = 0.0; // Inicializa raízes como 0.

        // Só calcula as raízes reais (se delta for não-negativo).
        if (delta >= 0.0)
        {
            // Fórmula de Bhaskara.
            raiz1 = (-b[i] + std::sqrt(delta)) / dois_a;
            raiz2 = (-b[i] - std::sqrt(delta)) / dois_a;
            // Acumula a soma das raízes.
            soma_sequencial += raiz1 + raiz2;
        }
        else
        {
            // Se delta < 0, as raízes permanecem 0.
            raiz1 = 0.0;
            raiz2 = 0.0;
        }

        // Imprime a equação e suas raízes (ou 0 se não houver raízes reais).
        std::cout << "Equação " << i + 1 << ": "
                  << a[i] << "x^2 + " << b[i] << "x + " << c[i] << " = 0"
                  << "\n  Raízes: x1=" << raiz1 << ", x2=" << raiz2
                  << "\n" << std::endl;
    }

    double tFim_seq = omp_get_wtime(); // Marca o tempo de fim.
    double tempo_seq = tFim_seq - tInicio_seq; // Calcula o tempo total.
    std::cout << "----------------------------------------" << std::endl;
    std::cout << "Soma Sequencial das " << N << " Raízes resultou em: " << soma_sequencial << std::endl;
    // Imprime o tempo formatado com 6 casas decimais.
    std::cout << "Tempo Sequencial: " << std::fixed << std::setprecision(6) << tempo_seq << " segundos" << std::endl;

    // --- Seção Paralela com atomic e critical ---

    // Ela usa 'atomic' em variáveis privadas 
    // e 'critical' para serializar quase todo o trabalho.
    double soma_atomic = 0.0; // Variável compartilhada para a soma.
    double tInicio_atomic = omp_get_wtime(); // Marca o tempo de início.

    // Inicia uma região paralela que divide as iterações do loop 'for'
    // entre as threads disponíveis.
    #pragma omp parallel for 
    for (int i = 0; i < N; ++i)
    {
        // Estas variáveis são PRIVADAS para cada iteração do loop
        // (ou seja, cada thread tem sua própria cópia).
        double b2 = 0.0;
        double quatroac = 0.0;
        double delta = 0.0;
        double dois_a = 0.0;
        double raiz1 = 0.0, raiz2 = 0.0;

        #pragma atomic
        b2 += b[i] * b[i];

        #pragma atomic
        quatroac += 4.0 * a[i] * c[i];

        #pragma atomic
        dois_a = 2.0 * a[i];

        #pragma critical
        {
            delta = b2 - quatroac; 
            if (delta >= 0.0)
            {
                raiz1 = (-b[i] + std::sqrt(delta)) / dois_a;
                raiz2 = (-b[i] - std::sqrt(delta)) / dois_a;

            }
            else
            {
                // Garante que raízes sejam 0 se delta < 0.
                raiz1 = 0.0;
                raiz2 = 0.0;
            }

            #pragma omp critical
            {
                soma_atomic += raiz1 + raiz2;
                std::cout << "Equação " << i + 1 << ": "
                      << a[i] << "x^2 + " << b[i] << "x + " << c[i] << " = 0"
                      << "\n  Raízes: x1=" << raiz1 << ", x2=" << raiz2
                      << "\n"
                      << std::endl;
            }
        }    
    }
    
    // Marca o tempo de fim e calcula a duração.
    double tFim_atomic = omp_get_wtime();
    double tempo_atomic = tFim_atomic - tInicio_atomic;
    std::cout << "----------------------------------------" << std::endl;
    // O rótulo "reduction" no print está incorreto no código original;
    // esta seção usa 'atomic' e 'critical', não 'reduction'.
    std::cout << "Soma Atomic (reduction) das " << N << " Raízes resultou em: " << soma_atomic << std::endl;
    std::cout << "Tempo Atomic: " << std::fixed << std::setprecision(6) << tempo_atomic << " segundos" << std::endl;

    // --- Paralelo usando barrier ---

    double soma_barrier = 0.0; // Acumulador compartilhado.
    double tInicio_barrier = omp_get_wtime(); // Marca o tempo de início.

    // Vetores compartilhados para armazenar os resultados de CADA thread.
    std::vector<double> raiz1_all(N), raiz2_all(N);

    // Inicia uma região paralela (um time de threads).
    #pragma omp parallel
    {
        // Divide o loop 'for' entre as threads do time.
        // 'schedule(static)' divide o trabalho em blocos de tamanho
        // aproximadamente igual, de forma estática (definida em compilação).
        #pragma omp for schedule(static)
        for (int i = 0; i < N; ++i)
        {
            // Cálculos locais (privados para cada iteração).
            double b2 = b[i] * b[i];
            double quatroac = 4.0 * a[i] * c[i];
            double delta = b2 - quatroac;
            double dois_a = 2.0 * a[i];

            // Se houver raízes reais, calcula e armazena nos vetores compartilhados.
            if (delta >= 0.0)
            {
                raiz1_all[i] = (-b[i] + std::sqrt(delta)) / dois_a;
                raiz2_all[i] = (-b[i] - std::sqrt(delta)) / dois_a;
            }
            else
            {
                // Armazena 0.0 se não houver raízes reais.
                raiz1_all[i] = 0.0;
                raiz2_all[i] = 0.0;
            }
        } // Fim do 'omp for' - barreira implícita aqui.

        // Diretiva de barreira explícita.
        // Garante que NENHUMA thread passe deste ponto até que TODAS
        // as threads tenham terminado seu trabalho no 'omp for' acima.
        // Isso assegura que os vetores 'raiz1_all' e 'raiz2_all' estão completos.
        #pragma omp barrier

        // Diretiva 'single': apenas UMA thread (qualquer uma) executará
        // este bloco de código.
        #pragma omp single
        {
            // Esta única thread agora pode, com segurança,
            // iterar por todos os resultados (que já foram calculados)
            // para somar e imprimir em ordem.
            for (int i = 0; i < N; ++i)
            {
                soma_barrier += raiz1_all[i] + raiz2_all[i];
                std::cout << "Equação " << i + 1 << ": "
                          << a[i] << "x^2 + " << b[i] << "x + " << c[i] << " = 0"
                          << "\n  Raízes: x1=" << raiz1_all[i] << ", x2=" << raiz2_all[i]
                          << "\n" << std::endl;
            }
        } // Fim do 'omp single'
    } // Fim do 'omp parallel'

    double tFim_barrier = omp_get_wtime(); // Marca o tempo de fim.
    double tempo_barrier = tFim_barrier - tInicio_barrier; // Calcula o tempo total.
    std::cout << "----------------------------------------" << std::endl;
    std::cout << "Soma Barrier das " << N << " Raízes resultou em: " << soma_barrier << std::endl;
    std::cout << "Tempo Barrier: " << std::fixed << std::setprecision(6) << tempo_barrier << " segundos" << std::endl;

    // --- Paralelo com ordered e reduction ---

    double soma_ordered = 0.0; // Acumulador.
    double tInicio_ordered = omp_get_wtime(); // Marca o tempo de início.

    // Combina as diretivas 'parallel for'.
    // 'ordered': Indica que o loop conterá uma seção 'omp ordered'.
    // 'reduction(+:soma_ordered)': A forma correta e eficiente de fazer
    //   uma soma paralela. O OpenMP cria uma cópia privada de 'soma_ordered'
    //   para cada thread, cada thread soma em sua cópia local, e no final,
    //   o OpenMP soma (reduz) todas as cópias privadas na variável original.
    // 'schedule(static)': Mesma estratégia de divisão de trabalho.
    #pragma omp parallel for ordered reduction(+:soma_ordered) schedule(static)
    for (int i = 0; i < N; ++i)
    {
        // Variáveis privadas para o cálculo.
        double b2 = b[i] * b[i];
        double quatroac = 4.0 * a[i] * c[i];
        double delta = b2 - quatroac;
        double dois_a = 2.0 * a[i];
        double r1 = 0.0, r2 = 0.0; // Raízes locais.

        if (delta >= 0.0)
        {
            r1 = (-b[i] + std::sqrt(delta)) / dois_a;
            r2 = (-b[i] - std::sqrt(delta)) / dois_a;
            // Esta soma é segura! Cada thread está somando na sua
            // cópia PRIVADA de 'soma_ordered' (graças ao 'reduction').
            soma_ordered += r1 + r2;
        }

        // Diretiva 'ordered': Garante que este bloco de código
        // será executado na mesma ordem das iterações do loop (i=0, i=1, ...).
        // Isso é essencial para imprimir os resultados na ordem correta,
        // sem misturá-los.
        #pragma omp ordered
        {
            std::cout << "Equação " << i + 1 << ": "
                      << a[i] << "x^2 + " << b[i] << "x + " << c[i] << " = 0"
                      << "\n  Raízes: x1=" << r1 << ", x2=" << r2
                      << "\n" << std::endl;
        }
    } // Fim do 'parallel for'. A redução final de 'soma_ordered' ocorre aqui.

    double tFim_ordered = omp_get_wtime(); // Marca o tempo de fim.
    double tempo_ordered = tFim_ordered - tInicio_ordered; // Calcula o tempo total.
    std::cout << "----------------------------------------" << std::endl;
    std::cout << "Soma Ordered das " << N << " Raízes resultou em: " << soma_ordered << std::endl;
    std::cout << "Tempo Ordered: " << std::fixed << std::setprecision(6) << tempo_ordered << " segundos" << std::endl;

    // --- Resumo Final ---
    // Imprime uma comparação de todos os tempos de execução.
    std::cout << "-------------------------------------------------------------" << std::endl;
    std::cout << "Resumo dos Tempos de Execucao:           Speedup:" << std::endl;
    std::cout << "Sequencial: " << std::fixed << std::setprecision(6) << tempo_seq << " s                   " << \
    std::fixed << std::setprecision(4) << (tempo_seq / tempo_seq) << std::endl;
    std::cout << "Atomic:     " << std::fixed << std::setprecision(6) << tempo_atomic << " s                   " << \
    std::fixed << std::setprecision(4) << (tempo_seq / tempo_atomic) << std::endl;
    std::cout << "Barrier:    " << std::fixed << std::setprecision(6) << tempo_barrier << " s                   " << \
    std::fixed << std::setprecision(4) << (tempo_seq / tempo_barrier) << std::endl;
    std::cout << "Ordered:    " << std::fixed << std::setprecision(6) << tempo_ordered << " s                   " << \
    std::fixed << std::setprecision(4) << (tempo_seq / tempo_ordered) << std::endl;
    std::cout << "-------------------------------------------------------------" << std::endl;

    return 0; // Programa terminou com sucesso.
}