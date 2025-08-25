#include <stdio.h>
#include <stdlib.h>
#include <time.h>



float * geraVetor(long int N){
    float* v = (float*) malloc(sizeof(float) * N);
    float a = 10.0;
    for(int i = 0;i < N;i++){
        v[i] = (float)rand()/(float)(RAND_MAX/a); //Numero entre 0 e 10
    }
    return v;
}
float produtoInterno(float *v1,float *v2,long int N){
    float v;
    for(int i = 0;i < N;i++){
        v += v1[i] * v2[i];
    }
    return v;
}

int main(){
    FILE *fp;
    float *v1;
    float *v2;
    float resultado;
    long int N = 10;
    srand(time(NULL));

    fp = fopen("output.bin","wb");
    if(fp == NULL){
        printf("Erro ao abrir o arquivo\n");
        return 1;
    }

    fwrite(&N,sizeof(long int),1,fp); //escreve o tamanho do vetor

    v1 = geraVetor(N);
    v2 = geraVetor(N);
    fwrite(v1,sizeof(float),N,fp); //escreve o vetor 1

    fwrite(v2,sizeof(float),N,fp);//escreve o vetor 2

    printf("Vetor 1: \n");
    for(int i = 0;i < N;i++){
        printf("%f ",v1[i]);
    }
    printf("\nVetor 2: \n");
    for(int i = 0;i < N;i++){  
        printf("%f ",v2[i]);
    }

    resultado = produtoInterno(v1,v2,N);
    fwrite(&resultado,sizeof(float),1,fp);
    fclose(fp);
    free(v1);
    free(v2);
    fread(&resultado,sizeof(float),1,fp);
    printf("Produto Interno: %f\n",resultado);

    return 0;
}