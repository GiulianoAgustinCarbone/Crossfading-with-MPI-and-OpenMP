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
#include <mpi.h>


int main(int argc, char* argv[]){
    int fotogramasXSegundo; //Cantidad de fotogramas del video
    int segundosVideo; //Segundos que tendra el video
    int fotogramasTotales; //Cantidad de fotogramas totales a generar
    int fotogramaIncial = 0; //Variable para indicar a cada proceso desde que fotograma empieza a crear
    int canales = 3;  //Indica la cantidad de colores que tendra la imagen. 3 canales es RGB
    char nombAux[260]; //Variable auxiliar donde se crea el nombre de los fotogramas
    char nombArchivoConColor[260]; //Nombre de la imagen a hacer cross-fading
    char *nombArchivoSinColor = "imagenGris.png"; //Nombre que tendra la imagen a escala de grises
    float opacidad; //Variable que almacena la opacidad de las imagenes
    int error = 0, errorGlobal = 0; //Variable utilizada para notificar a todos los procesos de un error


    clock_t inicio; //Variable que mide el tiempo actual cuando empieza el programa
    clock_t fin; //Variable que mide el tiempo actual cuando termina el programa
    int id, numeroPros, proceso,numPixel, fotograma, ancho, alto, numPixelSinColor; //Variables auxiliares
    unsigned char *imagen = NULL; //Variable para almacenar la imagen original
    unsigned char *imagenGris = NULL; //Variable para almacenar la imagen a escala de grises
    unsigned char *resultado = NULL; //Variable para almacenar los fotogramas

    //Inicializacion del procesamiento paralelo
    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &id); //Obtiene el id de cada proceso
    MPI_Comm_size(MPI_COMM_WORLD, &numeroPros); //Obtiene la cantidad de procesos creados
    printf("Proceso %d de %d\n", id, numeroPros);
    fflush(stdout);


    if(id == 0){ //El proceso 0 se encarga de pedir el nombre de la imagen a hacer Cross-Fading
        //Pedido del nombre de la imagen
        printf("\n\tBienvenido al programa generador de Cross-Fading de imagenes\n\n");
        printf("Ingrese el nombre de la imagen (el nombre sin la extension): ");
        fflush(stdout);
        scanf("%s", nombArchivoConColor);
        strcat(nombArchivoConColor, ".jpg"); //Asumo que trabaja con una imagen .jpg
        FILE *archivo = fopen(nombArchivoConColor, "r");
        if (archivo == NULL){
            printf("Error, el archivo no existe.");
            fflush(stdout);
            fclose(archivo);
            return -1;
        }
        fclose(archivo);
        //Pedido de la cantidad de segundos de la transición
        printf("\nIngrese la cantidad de segundos de la transicion [Se recomienda entre 1-5]: ");
        fflush(stdout);
        while(!scanf("%d", &segundosVideo) || segundosVideo < 1 || segundosVideo > 5 ){
            printf("Valor Invalido. Intenlo nuevamente.\n");
            printf("Ingrese la cantidad de segundos de la transicion [Se recomienda entre 1-5]: ");
            fflush(stdout);
        }

        //Pedido de la cantidad de segundos de la transición
        printf("\nIngrese la cantidad de fotogramas por segundo [Valor entre 1-60, se recomienda 25 o 30]: ");
        fflush(stdout);
        while(!scanf("%d", &fotogramasXSegundo) || fotogramasXSegundo < 1 || fotogramasXSegundo > 60 ){
            if(fotogramasXSegundo > 60){
                printf("El programa esta configurado para un limite de 60 segundos. Probar con un valor menor.");
            }
            else{
                printf("Valor Invalido. Intenlo nuevamente.");
            }
            printf("\nIngrese la cantidad de fotogramas por segundo [Valor entre 1-60, se recomienda 25 o 30]: ");
            fflush(stdout);
            
        }
        fotogramasTotales = fotogramasXSegundo * segundosVideo;
        printf("\nHay que crear %d fotogramas en total", fotogramasTotales);
        fflush(stdout);
        printf("\n\n");
        fflush(stdout);
        inicio = clock(); //Mide el tiempo en el cual empieza a ejecutar
    }
    MPI_Bcast(nombArchivoConColor,260,MPI_CHAR,0,MPI_COMM_WORLD); //Comparte a todos los procesos el nombre de la imagen
    //Todos los procesos cargan la imagen en memoria
    MPI_Bcast(&fotogramasTotales, 1, MPI_INT, 0, MPI_COMM_WORLD); //Comparte la cantidad de fotogramas totales entre todos los procesos
    //stbi_load carga los bytes de cada pixel de una imagen en un unico arreglo, en formato [r1,g1,b1,r2,g2,b2,....] O sea, primero el rojo, luego
    //el verde y despues el azul, y luego del azul sigue el rojo del siguiente pixel
    imagen = stbi_load(nombArchivoConColor, &ancho, &alto, NULL, canales);
    if (!imagen) { //Sino pudo cargar o no encontro la imagen:
        printf("Error: no se pudo cargar la imagen %s\n", nombArchivoConColor);
        fflush(stdout);
        error = 1; //Marca que hay un error
    }

    //Saca el maximo de los errores de cada proceso y lo retorta a todos los procesos (Si alguno tiene el valor 1 ese valor sera retornado)
    MPI_Allreduce(&error, &errorGlobal, 1, MPI_INT, MPI_MAX, MPI_COMM_WORLD);
    if(errorGlobal == 1){ //En caso de que el errorGlobal sea 1, significa que algun proceso tuvo un error
        MPI_Abort(MPI_COMM_WORLD, 1); //Aborta la ejecucion de todos los procesos
    }

    //Pide memoria para la imagen a escala de grises
    imagenGris = malloc(ancho*alto);
    if (!imagenGris){
        printf("Error de memoria\n");
        fflush(stdout);
        error = 1;
    }
    //Saca el maximo de los errores de cada proceso y lo retorta a todos los procesos (Si alguno tiene el valor 1 ese valor sera retornado)
    MPI_Allreduce(&error, &errorGlobal, 1, MPI_INT, MPI_MAX, MPI_COMM_WORLD);
    if(errorGlobal == 1){
        stbi_image_free(imagen); //Libera Memoria
        MPI_Abort(MPI_COMM_WORLD, 1); //Aborta la ejecucion de todos los procesos
    }


    //Creacion de la imagen a escala de grises
    for (numPixelSinColor = 0; numPixelSinColor < alto * ancho; numPixelSinColor++) {
        numPixel = numPixelSinColor*canales;
        // Conversion de un RGB a escala de grises: 0.299*R + 0.587*G + 0.114*B
        imagenGris[numPixelSinColor] = (unsigned char)(0.299*imagen[numPixel] + 0.587*imagen[numPixel+1]+ 0.114*imagen[numPixel+2]);
    }

    if(id == 0){ //El proceso 0 se encarga de crear la imagen a escala de grises
        if (!stbi_write_png(nombArchivoSinColor, ancho, alto, 1, imagenGris, ancho)) {
            printf("Error al guardar la imagen\n");
            fflush(stdout);
            error = 1;
        }
    }
    //Saca el maximo de los errores de cada proceso y lo retorta a todos los procesos (Si alguno tiene el valor 1 ese valor sera retornado)
    MPI_Allreduce(&error, &errorGlobal, 1, MPI_INT, MPI_MAX, MPI_COMM_WORLD);
    if(errorGlobal == 1){
        free(imagenGris); //Libera memoria
        stbi_image_free(imagen); //Libera memoria
        MPI_Abort(MPI_COMM_WORLD, 1); //Aborta la ejecucion de todos los procesos
    }



    ///Cross-Fading:
    ///El paralelismo se aplica paralelizando la creacion de fotogramas, repartiendolos entre los distintos procesos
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
    //Pide memoria para un arreglo donde se hiran construyendo fotogramas
    resultado = malloc(ancho*alto*canales);
    if (resultado == NULL) { //Sino pudo cargar o no encontro la imagen:
        printf("Error: no hay memoria disponible en el proceso %d\n", id);
        fflush(stdout);
        error = 1;
    }
    //Saca el maximo de los errores de cada proceso y lo retorta a todos los procesos (Si alguno tiene el valor 1 ese valor sera retornado)
    MPI_Allreduce(&error, &errorGlobal, 1, MPI_INT, MPI_MAX, MPI_COMM_WORLD);
    if(errorGlobal == 1){
        free(imagenGris); //Libera memoria
        stbi_image_free(imagen); //Libera memoria
        MPI_Abort(MPI_COMM_WORLD, 1); //Aborta la ejecucion de todos los procesos
    }


    for(fotograma = fotogramaIncial; fotograma<cant_fotogramas+fotogramaIncial; fotograma++){ //Por cada fotograma a generar
        opacidad = ((float)fotograma/fotogramasTotales); //Calcula la opacidad entre las imagenes
        for(numPixelSinColor = 0; numPixelSinColor < ancho*alto; numPixelSinColor++){ //Recorre toda la imagen haciendo el proceso de cross-fading
            numPixel = numPixelSinColor*canales;
            resultado[numPixel] = (imagenGris[numPixelSinColor] * opacidad + imagen[numPixel] * (1-opacidad));
            resultado[numPixel+1] = (imagenGris[numPixelSinColor]* opacidad + imagen[numPixel+1] * (1-opacidad));
            resultado[numPixel+2] = (imagenGris[numPixelSinColor]* opacidad + imagen[numPixel+2] * (1-opacidad));
        }
        sprintf(nombAux, "fotograma%03d.png", fotograma + 1); //Forma el nombre del archivo del fotograma
        if (!stbi_write_png(nombAux, ancho, alto, 3, resultado, ancho * canales)) { //Crea el fotograma en formato .png
            //En el caso de que no se pueda crear la imagen
            printf("Error al guardar la imagen\n");
            fflush(stdout);
            free(imagenGris); //Libera la memoria de la imagen a escala de grises
            stbi_image_free(imagen); //Libera la memoria de la imagen original
            free(resultado); //Libera el arreglo para los fotogramas
            return -1; //En este caso especifico no hago un aborto de todo el sistema, porque al controlar si hubo un error entre los procesos hago que un proceso
            //que este adelantado al resto tenga que esperar a los otros al hacer un MPI_BCAST(error) para que todos puedan ver si hubo un error en cada iteracion
        }
        printf("Creado fotograma %d\n", fotograma+1);
        fflush(stdout);

    }
    
    free(resultado); //Libera el arreglo para los fotogramas
    free(imagenGris); //Libera la memoria de la imagen a escala de grises
    stbi_image_free(imagen); //Libera la memoria de la imagen original
    MPI_Barrier(MPI_COMM_WORLD); //Espera a que finalicen todos los procesos para poder medir el tiempo
    if(id == 0){
        fin = clock(); //Mide el tiempo que tarda en terminar
        printf("Tiempo de Ejecucion del algoritmo: %.2f segundos\n", (float)(fin-inicio)/ CLOCKS_PER_SEC);
        fflush(stdout);
    }
    MPI_Finalize();


    return 0;
}
