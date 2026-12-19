[English](./README.md) | **Español**

# Cross-Fading de Imágenes en Paralelo (C, OpenMP, MPI)

## Resumen
Este proyecto es un código C que permite generar los fotogramas necesarios para realizar el Cross fading de una imagen a color a una imagen a escala de grises usando procesamiento paralelo.

## ¿Qué es el Cross fading?
El Cross fading es una técnica de transición suave entre dos imágenes, donde la primera imagen es reemplazada suavemente por una segunda mediante la generación de múltiples fotogramas que superponen ambas imágenes. Para este proyecto, se genera un efecto de transición suave de una imagen a color a su versión en blanco y negro. 

## El problema de realizar Cross fading
Como las imágenes pueden llegar a tener una gran resolución y para generar un efecto adecuado de Cross fading se requieren decenas de fotogramas por segundo, esta tarea puede resultar ser computacionalmente pesada si se requiere un efecto de varios segundos. 
Pero esta tarea se puede alivianar si se divide el trabajo de la generación de los fotogramas entre múltiples hilos y/o núcleos de una computadora, paralelizando las tareas y mejorando los tiempos de ejecución de esta tarea.

## Propuesta
Para poder reducir el tiempo de procesamiento desarrollé un código C que utiliza las bibliotecas MPI (Message Passing Interface) y OpenMP (Open Multi-Processing) para aprovechar los múltiples hilos y núcleos de la computadora y acelerar los tiempos necesarios para realizar los fotogramas que requiere un efecto de Cross fading. Ambas bibliotecas se utilizan para la paralelización de tareas complejas, en el caso de OpenMP divide bucles o bloques de código en múltiples hilos mientras que MPI divide en múltiples procesos.

En este proyecto se hicieron múltiples versiones, una utilizando únicamente OpenMP, otra usando solo MPI, una versión híbrida que emplea OpenMP y MPI y por último una versión que aplica procesamiento secuencial únicamente con fines comparativos con las técnicas de paralelismo.

También se usaron las librerías `stb_image` y `stb_image_write` para la lectura y creación de imágenes en C. 

Todos estos programas se compilan y se ejecutan por consola. No poseen interfaz gráfica (se ejecutan por línea de comandos).

Este es un ejemplo del resultado que se consiguió con este programa:

<p align="center">
  <img src="./assets/example.gif" alt="Ejemplo de Cross-fading" width="450">
</p>

Comparativa de los tiempos de creación (en segundos) de la totalidad de los fotogramas para los distintos algoritmos y en distintas configuraciones:

|            |   Configuración    | Imagen de 800x800 | Imagen de 2000x2000 | Imagen de 5000x5000 |
| ---------- | :----------------: | :---------------: | :-----------------: | ------------------- |
| Secuencial |         -          |       10.47       |        81.93        | 301.04              |
| MPI        |     1 Proceso      |       9.81        |        80.13        | 311.35              |
| MPI        |     2 Procesos     |       5.73        |        35.86        | 175.12              |
| MPI        |     4 Procesos     |       3.49        |        21.50        | 87.18               |
| MPI        |     8 Procesos     |       2.56        |        8.98         | 36.42               |
| OpenMP     |       1 Hilo       |       10.57       |        80.26        | 332.99              |
| OpenMP     |      2 Hilos       |       5.50        |        53.30        | 197.50              |
| OpenMP     |      4 Hilos       |       3.56        |        18.24        | 90.83               |
| OpenMP     |      8 Hilos       |       2.59        |        8.70         | 35.26               |
| Híbrido    |  1 Hilo 1 Proceso  |       10.40       |        77.55        | 302.70              |
| Híbrido    | 2 Hilos 1 Proceso  |       5.69        |        49.56        | 195.42              |
| Híbrido    | 1 Hilo 2 Procesos  |       5.72        |        48.82        | 199.05              |
| Híbrido    | 2 Hilos 2 Procesos |       3.57        |        19.46        | 98.74               |
| Híbrido    | 4 Hilos 1 Proceso  |       3.63        |        17.58        | 87.44               |
| Híbrido    | 1 Hilo 4 Procesos  |       3.42        |        18.57        | 83.54               |
| Híbrido    | 4 Hilos 2 Procesos |       2.56        |        8.83         | 36.62               |
| Híbrido    | 2 Hilos 4 Procesos |       2.50        |        9.03         | 35.22               |
| Híbrido    | 8 Hilos 1 Proceso  |       2.49        |        9.16         | 35.37               |
| Híbrido    | 1 Hilo 8 Procesos  |       2.49        |        9.02         | 35.60               |

Las pruebas se hicieron con una transición de 4 segundos y unos 25 fotogramas por segundo, lo que implica generar 100 fotogramas en total y se probaron en un AMD Ryzen 5 7535HS (6 núcleos físicos / 12 hilos), compilado con GCC y bandera -O2.

En estos resultados se puede ver claramente que, para imágenes de 2000x2000 o 5000x5000 pixeles, a medida que se duplicaban la cantidad de procesos y/o hilos el tiempo de procesamiento para generar todos los fotogramas del Cross fading se reducía a la mitad. El tiempo del algoritmo secuencial para una imagen de 5000x5000 pixeles (5 minutos) se llegó a reducir hasta los 35 segundos usando paralelismo.
En el caso de la imagen de 800x800 píxeles, aunque sí se ve una mejoría al aumentar el número de hilos y/o procesos, los tiempos no escalan de forma proporcional. Esto se debe a que, aunque el tiempo de generación de los fotogramas es el más importante, hay otros tiempos que no se pueden paralelizar e incluso aumentan mientras más se divide la tarea en partes, como puede ser el tiempo de comunicación entre procesos e hilos. Además, el tiempo final depende de cuando terminen todos los procesos/hilos de ejecutarse, y como todos ellos no ejecutan sus tareas a la misma velocidad exacta, el tiempo final va a depender del hilo/proceso que se ejecute más lento.
Sin embargo, incluso en el caso del algoritmo secuencial el tiempo es bastante bueno para una imagen pequeña, y en el caso de las imágenes grandes sí escala de forma proporcional a la cantidad de hilos y procesos, entonces estos tiempos no resultan un problema.

Otro resultado interesante es que, tanto el algoritmo de OpenMP, el de MPI y el híbrido no demostraron tener diferencias significativas en tiempos de ejecución, lo que implica que cualquiera de los tres se pueden utilizar para tareas de este tipo.

De está manera, este proyecto demuestra que mediante la paralelización con OpenMP y/o MPI se pueden obtener mejoras sustanciales para tareas computacionalmente pesadas, como en el Cross Fading, y es una técnica a tener en cuenta para evitar tiempos de procesamientos de horas o días.

## Estructura del Repositorio

Este repositorio cuenta con 4 carpetas, cada una conteniendo:
- Las librerías necesarias `stb_image.h` y `stb_image_write.h`.
- Imágenes de prueba (`imagen1.jpg`, `imagen2.jpg`, `imagen3.jpg`).
- El programa principal, `main.c` el cual se necesita compilar antes de ejecutar

Cada una de estas carpetas se diferencia en el funcionamiento de `main.c`, siendo que:
- En `Sequential` se encuentra el algoritmo de Cross Fading sin posibilidad de paralelismo, se ejecuta 100% secuencialmente.
- En `MPI` esta el algoritmo de Cross fading el cual permite paralelizar usando MPI.
- En `OpenMP` esta el algoritmo de Cross fading el cual permite paralelizar usando OpenMP.
- En `Hybrid MPI and OpenMP` esta el algoritmo de Cross fading el cual permite paralelizar usando OpenMP y/o MPI.
## Requisitos

Para poder compilar y ejecutar estos códigos, es necesario tener instalado `GCC` y `MPI`.