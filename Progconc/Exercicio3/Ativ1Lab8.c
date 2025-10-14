#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <semaphore.h>
#include <math.h>
#include <time.h>

sem_t Cheio;
sem_t BufferVazio;
sem_t mutexBuffer;

int N,M;
int Buffer[10000];
int terminada = 0;

int out = 0;

int ehPrimo(long long int n) {
    int i;
    if (n<=1) return 0;
    if (n==2) return 1;
    if (n%2==0) return 0;
    for (i=3; i<sqrt(n)+1; i+=2)
        if(n%i==0) return 0;
    return 1;
}

void *Insere(void *arg){
    int i = 0;
    sem_post(&BufferVazio);

    while(i < N){ //roda N vezes
        sem_wait(&BufferVazio); //checa condicao de buffer vazio
        
        sem_wait(&mutexBuffer);// exclusao mutua no buffer e em out

        int count_inseridos = 0;
        for(int t=0; t < M && i <N; t++){
            i++;
            Buffer[t] = i; 
            count_inseridos++;
        }
        
        out = 0;

        sem_post(&mutexBuffer);
        
        for(int k=0; k<count_inseridos; k++) {
            sem_post(&Cheio);
        }
    }
    
    sem_wait(&mutexBuffer);
    terminada = 1; // altera variavel que diz que não há mais números para inserir
    sem_post(&mutexBuffer);
    
    for(int k=0; k<M; k++) {
        sem_post(&Cheio);
    }
    
    pthread_exit(NULL);
}

void *Retira(void *arg){
    int item;
    int *primosEncontrados = malloc(sizeof(int)); 
    *primosEncontrados = 0;
    
    while(1){
        sem_wait(&Cheio);

        sem_wait(&mutexBuffer);
        
        if(terminada == 1){
            sem_post(&mutexBuffer); 
            pthread_exit((void *) primosEncontrados);
        }

        item = Buffer[out];
        out = (out + 1) % M;
        
        if (out == 0) {
            sem_post(&BufferVazio);
        }
        
        sem_post(&mutexBuffer);

        *primosEncontrados += ehPrimo(item);
    }
}

int main(int argc, char *argv[]) {
    pthread_t *tid;
    int nthreads = 5; // Valor de M precisa ser maior ou igual ao numero de threads para garantir corretude
    int idvencedor = -1; 
    int *qtd = NULL; 
    int maiorqtd = -1;
    int somaqtd = 0;
    int prod_tid_index;
    clock_t inicio, fim;
    double tempo;

    
    if(argc<3) {
        printf("Digite: %s <tamanho da sequencia N> <tamanho do canal de inteiros M>\n", argv[0]);
        return 1;
    }
    N = atoi(argv[1]);
    M = atoi(argv[2]);
    
    if (N < 0 || M <= 0 || M > 10000) {
        printf("Parametros invalidos: N>=0 e 0<M<=10000\n");
        return 1;
    }

    tid = (pthread_t*) malloc(sizeof(pthread_t)*(nthreads+1));
    if(tid==NULL) {puts("ERRO--malloc"); return 2;}

    sem_init(&mutexBuffer, 0, 1);
    sem_init(&Cheio,0,0); 
    sem_init(&BufferVazio,0,0);

    prod_tid_index = nthreads;

    inicio = clock();

    for(long int t=0; t<nthreads; t++) {
        if (pthread_create(&tid[t], NULL, Retira, (void*)t)) {
        printf("--ERRO: pthread_create() da thread %d\n", (int)t); 
        }
    }

    if (pthread_create(&tid[prod_tid_index], NULL, Insere, NULL)) {
        printf("--ERRO: pthread_create() do produtor\n"); exit(-1);
    }

    for (int t=0; t<nthreads; t++) {
        if (pthread_join(tid[t], (void **) &qtd)) {
            printf("--ERRO: pthread_join() da consumidora %d \n", t); exit(-1); 
        }
        
        if (qtd != NULL) {
             somaqtd += *qtd;
             if(*qtd > maiorqtd){
                 idvencedor = t;
                 maiorqtd = *qtd;
             }
             free(qtd); 
        }
    }
    
    if (pthread_join(tid[prod_tid_index], NULL)) {
        printf("--ERRO: pthread_join() do produtor \n"); exit(-1); 
    }
    fim = clock();
    tempo = ((double)(fim - inicio)) / CLOCKS_PER_SEC;
    printf("Tempo total : %f \n",tempo);

    printf("A quantidade de primos encontrados foi de %d\n", somaqtd);
    printf("A thread vencedora foi a thread %d com %d primos.\n", idvencedor, maiorqtd);

    sem_destroy(&Cheio);
    sem_destroy(&BufferVazio);
    sem_destroy(&mutexBuffer);
    free(tid);

    return 0;
}