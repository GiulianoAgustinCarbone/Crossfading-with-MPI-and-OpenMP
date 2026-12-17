#include <stdio.h>
#include <stdlib.h>

//Biblioteca para cargar una imagen:
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
//Biblioteca para crear una imagen:
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "stb_image_write.h"
//Biblioteca para medir el tiempo de ejecuci�n del algoritmo
#include <time.h>
//Biblioteca de MPI
#include<mpi.h>
//Biblioteca para usar OpenMP
#include <omp.h>


int main(int argc, char* argv[]){
    int fotogramasXSegundo; //Cantidad de fotogramas del video
    int segundosVideo; //Segundos que tendra el video
    int fotogramasTotales; //Cantidad de fotogramas totales a generar
    int fotogramaIncial = 0; //Variable para indicar a cada proceso desde que fotograma empieza a crear
    int canales = 3;  //Indica la cantidad de colores que tendra la imagen. 3 canales es RGB
    int numThreads; //Variable que almacena la cantidad de threads que se van a crear
    char nombArchivoConColor[260]; //Nombre de la imagen a hacer cross-fading
    char *nombArchivoSinColor = "grayImage.png"; //Nombre que tendra la imagen a escala de grises
    float opacidad; //Variable que almacena la opacidad de las imagenes
    int error = 0, errorGlobal = 0; //Variable utilizada para notificar a todos los procesos de un error

    clock_t inicio; //Variable que mide el tiempo actual cuando empieza el programa
    clock_t fin; //Variable que mide el tiempo actual cuando termina el programa
    int id, numeroPros, proceso,numPixel, fotograma, ancho, alto, numPixelSinColor ;
    unsigned char *imagen = NULL;
    unsigned char *imagenGris = NULL;
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &id); //Obtiene el id de cada proceso
    MPI_Comm_size(MPI_COMM_WORLD, &numeroPros); //Obtiene la cantidad de procesos creados

    if(id == 0){ //El proceso 0 se encarga de pedir el nombre de la imagen a hacer Cross-Fading
        printf("\n\tWelcome to the Image Cross-Fading Generator\n\n");
        printf("Enter the name of the image (without the extension): ");
        fflush(stdout);
        scanf("%s", nombArchivoConColor);
        strcat(nombArchivoConColor, ".jpg");
        FILE *archivo = fopen(nombArchivoConColor, "r");
        if (archivo == NULL){
            printf("Error, the file does not exist.");
            fclose(archivo);
            return -1;
        }
        fclose(archivo);
        //Pedido de la cantidad de threads
        printf("Enter the number of threads per process: ");
        fflush(stdout);
        while(!scanf("%d", &numThreads)){
            printf("\n\nInvalid value! Re-enter the number of threads: ");
            fflush(stdout);
        }
        fflush(stdout);

        printf("\nEnter the transition duration in seconds [1-5 recommended]: ");
        fflush(stdout);
        while(!scanf("%d", &segundosVideo) || segundosVideo < 1 || segundosVideo > 5 ){
            printf("Invalid value. Try again.\n");
            printf("\nEnter the transition duration in seconds [1-5 recommended]: ");
            fflush(stdout);
        }

        //Pedido de la cantidad de segundos de la transición
        printf("\nEnter the number of frames per second [A value between 1-60; 25 or 30 is recommended]: ");
        fflush(stdout);
        while(!scanf("%d", &fotogramasXSegundo) || fotogramasXSegundo < 1 || fotogramasXSegundo > 60 ){
            if(fotogramasXSegundo > 60){
                printf("The program is configured with a 60 FPS limit. Try a lower value.");
            }
            else{
                printf("Invalid value. Try again.\n");
            }
            printf("\nEnter the number of frames per second [A value between 1-60; 25 or 30 is recommended]: ");
            fflush(stdout);
            
        }
        fotogramasTotales = fotogramasXSegundo * segundosVideo;
        printf("\nA total of %d frames will be created", fotogramasTotales);
        printf("\n\n");
        fflush(stdout);
        inicio = clock(); //Mide el tiempo en el cual empieza a ejecutar
    }
    MPI_Bcast(nombArchivoConColor,260,MPI_CHAR,0,MPI_COMM_WORLD); //Comparte a todos los procesos el nombre de la imagen
    MPI_Bcast(&fotogramasTotales, 1, MPI_INT, 0, MPI_COMM_WORLD); //Comparte la cantidad de fotogramas totales entre todos los procesos
    MPI_Bcast(&numThreads,1,MPI_INT,0,MPI_COMM_WORLD); //Comparte a todos los procesos la cantidad de threads
    omp_set_num_threads(numThreads); //Setea la cantidad de threads.
    //Pide memoria para la imagen
    imagen = stbi_load(nombArchivoConColor, &ancho, &alto, NULL, canales);
    //stbi_load carga los bytes de cada pixel de una imagen en un unico arreglo, en formato [r1,g1,b1,r2,g2,b2,....] O sea, primero el rojo, luego
    //el verde y despues el azul, y luego del azul sigue el rojo del siguiente pixel
    if (!imagen) { //Sino pudo cargar o no encontro la imagen:
        printf("Error: could not load the image %s\n", nombArchivoConColor);
        fflush(stdout);
        error = 1;
    }
    MPI_Allreduce(&error, &errorGlobal, 1, MPI_INT, MPI_MAX, MPI_COMM_WORLD);
    if(errorGlobal == 1){ //En caso de que el errorGlobal sea 1, significa que algun proceso tuvo un error
        MPI_Abort(MPI_COMM_WORLD, 1); //Aborta la ejecucion de todos los procesos
    }



    //Pide memoria para la imagen a escala de grises
    imagenGris = malloc(ancho*alto);
    if (imagenGris == NULL){
        printf("Memory error\n");
        fflush(stdout);
        error = 1;
    }
    MPI_Allreduce(&error, &errorGlobal, 1, MPI_INT, MPI_MAX, MPI_COMM_WORLD);
    if(errorGlobal == 1){ //En caso de que el errorGlobal sea 1, significa que algun proceso tuvo un error
        stbi_image_free(imagen); //Libera la memoria de la imagen original
        MPI_Abort(MPI_COMM_WORLD, 1); //Aborta la ejecucion de todos los procesos
    }


    //Distribuye paralelamente las iteraciones para crear la imagen a escala de grises
    #pragma omp parallel for private(numPixel)
    for (numPixelSinColor = 0; numPixelSinColor < alto*ancho; numPixelSinColor++) {
        numPixel = numPixelSinColor*canales;
        // Conversion de un RGB a escala de grises: 0.299*R + 0.587*G + 0.114*B
        imagenGris[numPixelSinColor] = (unsigned char)(0.299*imagen[numPixel] + 0.587*imagen[numPixel+1]+ 0.114*imagen[numPixel+2]);
    }

    if(id == 0){
        if (!stbi_write_png(nombArchivoSinColor, ancho, alto, 1, imagenGris, ancho)) { //Convierte el arreglo en una imagen png
            printf("Error saving the image\n");
            fflush(stdout);
            error = 1;
        }
    }
    MPI_Allreduce(&error, &errorGlobal, 1, MPI_INT, MPI_MAX, MPI_COMM_WORLD);
    if(errorGlobal == 1){ //En caso de que el errorGlobal sea 1, significa que algun proceso tuvo un error
        free(imagenGris); //Libera la memoria de la imagen a escala de grises
        stbi_image_free(imagen); //Libera la memoria de la imagen original
        MPI_Abort(MPI_COMM_WORLD, 1); //Aborta la ejecucion de todos los procesos
    }



    ///Cross-Fading:

    //Como la cantidad de fotogramas para cada proceso puede ser desigual, cada proceso calcula cuantos fotogramas se debe encargar
    int cant_fotogramas = fotogramasTotales / numeroPros;
    int resto = fotogramasTotales % numeroPros; //Calcula si hay resto, entonces habra procesos que tendran que procesar un fotograma extra
    if(id < resto){ //Esto se usa en el caso especifico que la cantidad de pixeles a repartir entre los procesos no sea simetrica
        cant_fotogramas++;
    }

    if(id == 0){ //El proceso 0 calcula desde que fotograma debe empezar cada proceso
        int fotogramasXProceso = cant_fotogramas;
        for(proceso = 1; proceso<numeroPros; proceso++){
            fotogramaIncial += fotogramasXProceso;
            if(proceso == resto){
                fotogramasXProceso--;
            }

            MPI_Send(&fotogramaIncial,1,MPI_INT,proceso,0,MPI_COMM_WORLD); //Envia el numero del fotograma inicial a cada proceso
        }
        fotogramaIncial = 0;
    }
    else{ //Sino es el proceso 0, entonces debe esperar que el proceso 0 le diga desde que fotograma empieza
        MPI_Recv(&fotogramaIncial,1,MPI_INT,0,0,MPI_COMM_WORLD,MPI_STATUS_IGNORE);
    }



    ///El paralelismo se aplica paralelizando la creacion de fotogramas, repartiendo primero los fotogramas entre los procesos, y luego en cada proceso se reparten las iteraciones entre los threads
    #pragma omp parallel for private(opacidad,numPixelSinColor,numPixel)
    for(fotograma = fotogramaIncial; fotograma<cant_fotogramas+fotogramaIncial; fotograma++){ //Por cada fotograma a generar
        if(error == 1){ //En el caso de que haya un error, como OpenMP no permite el uso de break o return, debo saltar las iteraciones
            continue;
        }

        unsigned char *resultado = malloc(ancho*alto*canales); //Se crea la memoria en cada iteracion y no fuera del for para evitar un problema de crear la region paralela y que modifiquen la reparticion de fotogramas entre procesos
        if (resultado == NULL) { //Sino pudo cargar o no encontro la imagen:
            int idThread = omp_get_thread_num();
            printf("Error: No memory available in process %d, thread %d\n", id, idThread);
            fflush(stdout);
            error = 1;
        }

        opacidad = ((float)fotograma/fotogramasTotales); //Calcula la opacidad entre las imagenes
        for (numPixelSinColor = 0; numPixelSinColor < alto*ancho; numPixelSinColor++){ //Recorre toda la imagen haciendo el proceso de cross-fading
            numPixel = numPixelSinColor*canales; //Por cada pixel en la escala de grises hay 3 pixeles en la imagen original
            resultado[numPixel] = (imagenGris[numPixelSinColor] * opacidad + imagen[numPixel] * (1-opacidad));
            resultado[numPixel+1] = (imagenGris[numPixelSinColor]* opacidad + imagen[numPixel+1] * (1-opacidad));
            resultado[numPixel+2] = (imagenGris[numPixelSinColor]* opacidad + imagen[numPixel+2] * (1-opacidad));
        }
        char nombAux[260];
        sprintf(nombAux, "frame%03d.png", fotograma + 1); //Forma el nombre del archivo del fotograma
        if (!stbi_write_png(nombAux, ancho, alto, 3, resultado, ancho * canales)) { //Crea el fotograma en formato .png
            printf("Error saving the image\n");
            fflush(stdout);
            error = 1; //Setea el error en 1
        }
        printf("Frame %d created\n", fotograma+1);
        fflush(stdout);
        free(resultado); //Libera el arreglo para los fotogramas para cada thread
    }

    free(imagenGris); //Libera la memoria de la imagen a escala de grises
    stbi_image_free(imagen); //Libera la memoria de la imagen original
    MPI_Barrier(MPI_COMM_WORLD);
    if(id == 0){
        fin = clock(); //Mide el tiempo que tarda en terminar
        printf("Algorithm execution time: %.2f seconds\n", (float)(fin-inicio)/ CLOCKS_PER_SEC);
        fflush(stdout);
    }
    MPI_Finalize();


    return 0;
}
