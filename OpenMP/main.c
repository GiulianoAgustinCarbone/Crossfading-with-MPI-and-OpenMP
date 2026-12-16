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
//Biblioteca para usar OpenMP
#include <omp.h>



int main(){
    int fotogramasXSegundo; //Cantidad de fotogramas del video
    int segundosVideo; //Segundos que tendra el video
    int fotogramasTotales = fotogramasXSegundo * segundosVideo; //Cantidad de fotogramas totales a generar
    int canales = 3; //Indica la cantidad de colores que tendra la imagen. 3 canales es RGB
    int numThreads; //Variable que almacena la cantidad de threads que se van a crear
    char nombArchivoConColor[260]; //Nombre de la imagen a hacer cross-fading
    char *nombArchivoSinColor = "imagenGris.png"; //Nombre que tendra la imagen a escala de grises
    float opacidad; //Variable que almacena la opacidad de las imagenes
    int numPixel, numPixelSinColor, fotograma, ancho, alto; //Variables auxiliares
    clock_t inicio; //Variable que mide el tiempo actual cuando empieza el programa
    clock_t fin; //Variable que mide el tiempo actual cuando termina el programa
    int error = 0; //Variable utilizada para notificar a todos los procesos de un error

    //Pedido del nombre de la imagen
    printf("\n\tBienvenido al programa generador de Cross-Fading de imagenes\n\n");
    printf("Ingrese el nombre de la imagen (el nombre sin la extension): ");
    scanf("%s", nombArchivoConColor);
    strcat(nombArchivoConColor, ".jpg");
    FILE *archivo = fopen(nombArchivoConColor, "r");
    if (archivo == NULL){
        printf("Error, el archivo no existe.");
        fclose(archivo);
        return -1;
    }
    fclose(archivo);
    printf("\n\n");
    //Pedido de la cantidad de threads
    printf("Ingrese la cantidad de threads por proceso: ");
    while(!scanf("%d", &numThreads)){
        printf("\n\nValor Invalido! Ingrese nuevamente la cantidad de threads:");
        fflush(stdout);
    }
    
    //Pedido de la cantidad de segundos de la transición
    printf("\nIngrese la cantidad de segundos de la transicion [Se recomienda entre 1-5]: ");
    while(!scanf("%d", &segundosVideo) || segundosVideo < 1 || segundosVideo > 5 ){
        printf("Valor Invalido. Intenlo nuevamente.\n");
        printf("Ingrese la cantidad de segundos de la transicion [Se recomienda entre 1-5]: ");
        
    }

    //Pedido de la cantidad de segundos de la transición
    printf("\nIngrese la cantidad de fotogramas por segundo [Valor entre 1-60, se recomienda 25 o 30]: ");
    while(!scanf("%d", &fotogramasXSegundo) || fotogramasXSegundo < 1 || fotogramasXSegundo > 60 ){
        if(fotogramasXSegundo > 60){
            printf("El programa esta configurado para un limite de 60 segundos. Probar con un valor menor.");
        }
        else{
            printf("Valor Invalido. Intenlo nuevamente.");
        }
        printf("\nIngrese la cantidad de fotogramas por segundo [Valor entre 1-60, se recomienda 25 o 30]: ");
        
    }
    fotogramasTotales = fotogramasXSegundo * segundosVideo;
    printf("\nHay que crear %d fotogramas en total", fotogramasTotales);
    printf("\n\n");
    omp_set_num_threads(numThreads); //Setea la cantidad de threads que tendra la ejecucion

    inicio = clock(); //Mide el tiempo en el cual empieza a ejecutar

    //Pide memoria para la imagen
    //stbi_load carga los bytes de cada pixel de una imagen en un unico arreglo, en formato [r1,g1,b1,r2,g2,b2,....] O sea, primero el rojo, luego
    //el verde y despues el azul, y luego del azul sigue el rojo del siguiente pixel
    unsigned char *imagen = stbi_load(nombArchivoConColor, &ancho, &alto, NULL, canales);
    if (!imagen) { //Sino pudo o no encontro la imagen, no realiza nada
        printf("Error: no se pudo cargar la imagen %s\n", nombArchivoConColor);
    }
    else{
        unsigned char *imagenGris;
        //Pide memoria para la imagen a escala de grises
        imagenGris = malloc(ancho*alto);
        if (imagenGris == NULL){
            printf("Error de memoria\n");
            stbi_image_free(imagen);
            return 1; //Finaliza el programa
        }

        //Distribuye paralelamente las iteraciones para crear la imagen a escala de grises
        #pragma omp parallel for
        for (numPixelSinColor = 0; numPixelSinColor < alto*ancho; numPixelSinColor++){
            numPixel = numPixelSinColor*canales;
            // Conversion de un RGB a escala de grises: 0.299*R + 0.587*G + 0.114*B
            imagenGris[numPixelSinColor] = (unsigned char)(0.299*imagen[numPixel] + 0.587*imagen[numPixel+1]+ 0.114*imagen[numPixel+2]);
        }
        if (!stbi_write_png(nombArchivoSinColor, ancho, alto, 1, imagenGris, ancho)) { //Convierte el arreglo en una imagen png
            printf("Error al guardar la imagen\n");
            free(imagenGris); //Libera la memoria de la imagen a escala de grises
            stbi_image_free(imagen); //Libera la memoria de la imagen original
            return -1;
        }

        ///Cross-Fading:

        //Crea una region paralela para poder separar las variables de cada thread
        #pragma omp parallel shared(error)
        {
            unsigned char *resultado = malloc(ancho * alto * canales);
            if (resultado == NULL) {
                #pragma omp critical
                {
                    int id = omp_get_thread_num();
                    printf("Error de memoria en el thread %d\n", id);
                    error = 1;
                }
            }

            ///Distribuye paralelamente los fotogramas a crear entre los distintos threads
            #pragma omp for private(opacidad,numPixelSinColor,numPixel)
            for(fotograma = 0; fotograma<fotogramasTotales; fotograma++){ //Por cada fotograma a generar
                if(error == 1){ //En el caso de que haya un error, como OpenMP no permite el uso de break o return en una region paralela, se deben saltear las iteraciones
                    continue;
                }
                opacidad = ((float)fotograma/fotogramasTotales); //Calcula la opacidad entre las imagenes
                for (numPixelSinColor = 0; numPixelSinColor < alto*ancho; numPixelSinColor++){ //Recorre toda la imagen haciendo el proceso de cross-fading
                    numPixel = numPixelSinColor*canales; //Por cada pixel en la escala de grises hay 3 pixeles en la imagen original
                    resultado[numPixel] = (imagenGris[numPixelSinColor] * opacidad + imagen[numPixel] * (1-opacidad));
                    resultado[numPixel+1] = (imagenGris[numPixelSinColor]* opacidad + imagen[numPixel+1] * (1-opacidad));
                    resultado[numPixel+2] = (imagenGris[numPixelSinColor]* opacidad + imagen[numPixel+2] * (1-opacidad));
                }
                char nombAux[260];
                sprintf(nombAux, "fotograma%03d.png", fotograma + 1); //Forma el nombre del archivo del fotograma
                if (!stbi_write_png(nombAux, ancho, alto, 3, resultado, ancho * canales)) { //Crea el fotograma en formato .png
                    printf("Error al guardar la imagen\n");
                    error = 1; //Setea el error en 1
                }else{
                     printf("Creado fotograma %d\n", fotograma+1);
                }

            }
            free(resultado); //Libera el arreglo para los fotogramas para cada thread
        }
        free(imagenGris);
        stbi_image_free(imagen); //Libera la memoria de la imagen

    }
    fin = clock(); //Mide el tiempo que tarda en terminar
    printf("Tiempo de Ejecucion del algoritmo: %.2f segundos\n", (float)(fin-inicio)/ CLOCKS_PER_SEC);



    return 0;
}
