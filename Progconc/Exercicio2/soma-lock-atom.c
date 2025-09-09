#include <stdio.h>
#include <stdlib.h> 
#include <pthread.h>

long int soma = 0;
pthread_mutex_t mutex; 
pthread_cond_t condsoma; 
pthread_cond_t condprint; 
int ativas = 0; 
int pode_somar = 1; 

// funcao executada pelas threads somadoras
void *ExecutaTarefa (void *arg) {
    long int id = (long int) arg;
    printf("Thread : %ld esta executando...\n", id);

    for (int i=0; i<100000; i++) {
        pthread_mutex_lock(&mutex);
        
        while (!pode_somar) {
            pthread_cond_wait(&condsoma, &mutex);
        }
        
        soma++;
        
        if (soma % 1000 == 0) {
            pode_somar = 0; // Bloqueia as threads somadoras
            pthread_cond_signal(&condprint); // Sinaliza para a thread de impressao
        }
        
        pthread_mutex_unlock(&mutex);
    }
    
    pthread_mutex_lock(&mutex);
    ativas--;
    printf("Thread : %ld terminou! ativas = %d\n", id, ativas);
    
    // Se a thread que terminou é a última, sinaliza para 'extra'
    if (ativas == 0) {
        pthread_cond_signal(&condprint);
    }
    pthread_mutex_unlock(&mutex);

    pthread_exit(NULL);
}

// funcao executada pela thread de log
void *extra (void *args) {
    printf("Extra : esta executando...\n");
    while (1) {
        pthread_mutex_lock(&mutex);


        while (soma % 1000 != 0 && ativas > 0) {
            pthread_cond_wait(&condprint, &mutex);
        }

        // Condição de saída: se não há mais threads ativas
        if (ativas == 0) {
             pthread_mutex_unlock(&mutex);
             break;
        }
        
        if(pode_somar == 0){
        printf("soma = %ld \n", soma);
        }
        pode_somar = 1; // Permite que as threads somadoras continuem
        pthread_cond_broadcast(&condsoma); // Acorda todas as threads somadoras

        pthread_mutex_unlock(&mutex);
    }
    printf("Extra : terminou!\n");
    pthread_exit(NULL);
}

// fluxo principal
int main(int argc, char *argv[]) {
    pthread_t *tid; // identificadores das threads no sistema
    int nthreads; // qtde de threads (passada linha de comando)
    
    //--le e avalia os parametros de entrada
    if(argc<2) {
        printf("Digite: %s <numero de threads>\n", argv[0]);
        return 1;
    }
    nthreads = atoi(argv[1]);
    ativas = nthreads;

    //--aloca as estruturas
    tid = (pthread_t*) malloc(sizeof(pthread_t)*(nthreads+1));
    if(tid==NULL) {puts("ERRO--malloc"); return 2;}

    //--inicializa o mutex (lock de exclusao mutua)
    pthread_mutex_init(&mutex, NULL);
    pthread_cond_init (&condsoma, NULL);
    pthread_cond_init (&condprint, NULL);

    //--cria as threads
    for(long int t=0; t<nthreads; t++) {
        if (pthread_create(&tid[t], NULL, ExecutaTarefa, (void *)t)) {
            printf("--ERRO: pthread_create()\n"); exit(-1);
        }
    }

    //--cria thread de log
    if (pthread_create(&tid[nthreads], NULL, extra, NULL)) {
        printf("--ERRO: pthread_create()\n"); exit(-1);
    }

    //--espera todas as threads terminarem
    for (int t=0; t<nthreads+1; t++) {
        if (pthread_join(tid[t], NULL)) {
            printf("--ERRO: pthread_join() \n"); exit(-1); 
        } 
    } 

    //--finaliza o mutex
    pthread_mutex_destroy(&mutex);
    pthread_cond_destroy(&condsoma);
    pthread_cond_destroy(&condprint);
    
    printf("Valor de 'soma' = %ld\n", soma);

    return 0;
}