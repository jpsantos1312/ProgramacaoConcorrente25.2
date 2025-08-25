#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <time.h>

float *v1;
float *v2;

typedef struct {
   //tamanho do vetor
   long int tam;
   //numero de threads 
   short int nthreads;
   //identificador da thread
   short int id;
} t_args;  

void * produtoInterno(void * arg){
    t_args *args = (t_args*) arg;
    long int ini, fim, fatia;
    float *ret;
    float soma_local = 0;

    fatia = args->tam / args->nthreads; //tamanho do bloco de dados de cada thread
    ini = args->id * fatia;
    fim = ini + fatia;
    if(args->id == (args->nthreads - 1)) fim = args->tam;

    for(long int i = ini; i < fim; i++){
        soma_local += v1[i] * v2[i];
    }

    ret = (float*) malloc(sizeof(float)); //retorna o resultado da soma
    if(ret != NULL) *ret = soma_local;
    else printf("--ERRO: malloc() thread\n");
    pthread_exit((void*) ret);
    return NULL;
}

int main(int argc, char * argv[]){
    int nthreads;
    FILE *fp;
    long int N;
    float resultadoseq;
    float *resultadoconc;
    float somaresultadoconc = 0;
    pthread_t *tid_sistema;
    clock_t inicio, fim;
    double tempo;
    

    if(argc<2) {
        printf("--ERRO: informe a qtde de threads <%s> <nthreads>\n", argv[0]);
        return 1;
    }
    nthreads = atoi(argv[1]); //numero de threads
    fp = fopen("output.bin","rb"); //abre o arquivo para leitura
    if(fp == NULL){
        printf("Erro ao abrir o arquivo\n");
        return 1;
    }
    fread(&N,sizeof(long int),1,fp); //le o tamanho do vetor
    v1 = (float*) malloc(sizeof(float) * N); //aloca espaco para os vetores
    v2 = (float*) malloc(sizeof(float) * N);
    fread(v1,sizeof(float),N,fp);
    fread(v2,sizeof(float),N,fp);

    tid_sistema = (pthread_t*) malloc(sizeof(pthread_t)*nthreads);
    if(tid_sistema==NULL){
       printf("--ERRO: malloc\n");
       return 2;
    }

    inicio = clock();
    for(long int i=0; i<nthreads; i++) {
        t_args *args;
        args = (t_args*) malloc(sizeof(t_args));
        if(args==NULL) {    
        printf("--ERRO: malloc argumentos\n"); exit(-1);
        }
        args->tam = N; //tamanho do vetor
        args->nthreads = nthreads; //numero de threads
        args->id = i; //identificador da thread
        if (pthread_create(&tid_sistema[i], NULL, produtoInterno, (void*) args)) {
            printf("--ERRO: pthread_create()\n"); exit(-1);
        }
    }
        //espera todas as threads terminarem e recebe os valores retornados
    for (int i=0; i<nthreads; i++) {
        if (pthread_join(tid_sistema[i], (void*) &resultadoconc)) {
            printf("--ERRO: pthread_join() da thread %d\n", i);
        }
        somaresultadoconc += *resultadoconc;
   }  

    fim = clock();
    tempo = ((double)(fim - inicio)) / CLOCKS_PER_SEC;
    printf("Tempo para calcular produto interno concorrente: %f segundos\n", tempo);

    fread(&resultadoseq,sizeof(float),1,fp);
    double variação = (resultadoseq - somaresultadoconc)/resultadoseq;
    printf("Produto Interno Sequencial: %f\n",resultadoseq);
    printf("Produto Interno Concorrente: %f\n",somaresultadoconc);
    printf("Variacao: %f\n",variação);

     free(v1);
     free(v2);
     free(tid_sistema);
     fclose(fp);
     return 0;
}