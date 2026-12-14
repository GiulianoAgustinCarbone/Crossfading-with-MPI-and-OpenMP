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



int main(){
    int fotogramasXSegundo; //Cantidad de fotogramas del video
    int segundosVideo; //Segundos que tendra el video
    int fotogramasTotales; //Cantidad de fotogramas totales a generar
    int canales = 3; //Indica la cantidad de colores que tendra la imagen. 3 canales es RGB
    char nombArchivoConColor[260]; //Nombre de la imagen a hacer cross-fading
    char *nombArchivoSinColor = "imagenGris.png"; //Nombre que tendra la imagen a escala de grises
    float opacidad; //Variable que almacena la opacidad de las imagenes
    int numPixel, numPixelSinColor, fotograma, ancho, alto; //Variables auxiliares
    clock_t inicio; //Variable que mide el tiempo actual cuando empieza el programa
    clock_t fin; //Variable que mide el tiempo actual cuando termina el programa

    //Pedido del nombre de la imagen
    printf("\n\tBienvenido al programa generador de Cross-Fading de imagenes\n\n");
    printf("Ingrese el nombre de la imagen (el nombre sin la extension): ");
    scanf("%s", nombArchivoConColor);
    strcat(nombArchivoConColor, ".jpg"); //Asumo que trabaja con una imagen .jpg
    FILE *archivo = fopen(nombArchivoConColor, "r");
    if (archivo == NULL){
        printf("Error, el archivo no existe.");
        fclose(archivo);
        return -1;
    }
    fclose(archivo);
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


    inicio = clock(); //Mide el tiempo en el cual empieza a ejecutar

    //Pide memoria para la imagen
    unsigned char *imagen = stbi_load(nombArchivoConColor, &ancho, &alto, NULL, canales);
    //stbi_load carga los bytes de cada pixel de una imagen en un unico arreglo, en formato [r1,g1,b1,r2,g2,b2,....] O sea, primero el rojo, luego
        //el verde y despues el azul, y luego del azul sigue el rojo del siguiente pixel
    if (imagen == NULL) { //Si no pudo o no encontro la imagen:
        printf("Error: no se pudo cargar la imagen %s\n", nombArchivoConColor);
        return -1; //Finaliza el programa
    }

    unsigned char *imagenGris;
    //Pide memoria para el arreglo donde se almacenara la imagen a escala de grises
    imagenGris = malloc(ancho*alto);
    if (imagenGris == NULL){ //Si no pudo pedir memoria
        printf("Error de memoria\n");
        stbi_image_free(imagen); ///Se utiliza esta funcion para el arreglo imagen y no un free porque imagen se cargo con la funcion "stbi_load"
        return -1; //Finaliza el programa
    }

    //Creacion de la imagen a escala de grises
    for (numPixelSinColor = 0; numPixelSinColor < alto * ancho; numPixelSinColor++) {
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
    //Crea un arreglo donde se almacenaran los fotogramas generados
    unsigned char *resultado = malloc(ancho*alto*canales);
    char nombAux[260];
    for(fotograma = 0; fotograma<fotogramasTotales; fotograma++){ //Por cada fotograma a generar
        opacidad = ((float)fotograma/(fotogramasXSegundo*segundosVideo)); //Calcula la opacidad entre las imagenes
        for (numPixelSinColor = 0; numPixelSinColor < alto*ancho; numPixelSinColor++) { //Recorre toda la imagen haciendo el proceso de cross-fading
            numPixel = numPixelSinColor*canales; //Por cada pixel en la escala de grises hay 3 pixeles en la imagen original
            resultado[numPixel] = (imagenGris[numPixelSinColor] * opacidad + imagen[numPixel] * (1-opacidad));
            resultado[numPixel+1] = (imagenGris[numPixelSinColor]* opacidad + imagen[numPixel+1] * (1-opacidad));
            resultado[numPixel+2] = (imagenGris[numPixelSinColor]* opacidad + imagen[numPixel+2] * (1-opacidad));
        }
        sprintf(nombAux, "fotograma%03d.png", fotograma + 1); //Forma el nombre del archivo del fotograma
        if (!stbi_write_png(nombAux, ancho, alto, 3, resultado, ancho * canales)) { //Crea el fotograma en formato .png
            //En el caso de que no se pueda crear la imagen
            printf("Error al guardar la imagen\n");
            free(imagenGris); //Libera la memoria de la imagen a escala de grises
            stbi_image_free(imagen); //Libera la memoria de la imagen original
            free(resultado); //Libera el arreglo para los fotogramas
            return -1; //Finaliza el programa
        }
        printf("Creado fotograma %d\n", fotograma+1);

    }
    free(resultado); //Libera el arreglo para los fotogramas
    free(imagenGris); //Libera la memoria de la imagen a escala de grises
    stbi_image_free(imagen); //Libera la memoria de la imagen original
    fin = clock(); //Mide el tiempo que tarda en terminar
    printf("Tiempo de Ejecucion del algoritmo: %.2f segundos\n", (float)(fin-inicio)/ CLOCKS_PER_SEC);

    return 0;
}
