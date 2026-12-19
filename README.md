**English** | [Español](./README.es.md)

# Parallel Image Cross-Fading (C, OpenMP, MPI)

## Summary
This is a C language project that generates the frames required to perform cross-fading from a color image to a grayscale image using parallel processing.

## What is Cross-Fading?
Cross-fading is a smooth transition technique between two images, in which the first one is gradually replaced by the second one through the generation of multiple frames that blend both images. For this project, the smooth transition effect is generated from a color image to its black-and-white version.

## The Challenge of Performing Cross-Fading
Since images can have a very high resolution, and generating an effective cross-fading effect requires dozens of frames per second, this task can become computationally intensive if the effect is intended to last several seconds.

However, this task can be made less demanding by distributing the work of creating the individual frames across multiple threads and/or cores of a computer, thereby parallelizing the workload and improving execution time.

## Proposal
To reduce processing time, I developed C code that uses the MPI (Message Passing Interface) and OpenMP (Open Multi-Processing) libraries to take advantage of the computer's multiple threads and cores, accelerating the generation of the frames required for a cross-fading effect. Both libraries are used for complex task parallelization: OpenMP divides loops or blocks of code into multiple threads, while MPI divides the workload into multiple processes.

Multiple program versions were created for this project: one using only OpenMP, another using only MPI, a hybrid version employing OpenMP and MPI, and finally a sequential version, included solely for comparison with the parallelization techniques.

Additionally, the `stb_image` and `stb_image_write` libraries were used for reading and writing images in C.

All of these programs are compiled and executed from the console. They do not have a graphical interface (they run via the command line).

This is an example of the result achieved with these programs:

<p align="center">
  <img src="./assets/example.gif" alt="Cross-fading example" width="450">
</p>

Comparison of the generation time (in seconds) of all frames across different algorithms and configurations:

|            |     Configuration     | 800x800 image | 2000x2000 image | 5000x5000 image |
| ---------- | :-------------------: | :-----------: | :-------------: | :-------------: |
| Sequential |           -           |     10.47     |      81.93      |     301.04      |
| MPI        |       1 Process       |     9.81      |      80.13      |     311.35      |
| MPI        |      2 Processes      |     5.73      |      35.86      |     175.12      |
| MPI        |      4 Processes      |     3.49      |      21.50      |      87.18      |
| MPI        |      8 Processes      |     2.56      |      8.98       |      36.42      |
| OpenMP     |       1 Thread        |     10.57     |      80.26      |     332.99      |
| OpenMP     |       2 Threads       |     5.50      |      53.30      |     197.50      |
| OpenMP     |       4 Threads       |     3.56      |      18.24      |      90.83      |
| OpenMP     |       8 Threads       |     2.59      |      8.70       |      35.26      |
| Hybrid     |  1 Thread 1 Process   |     10.40     |      77.55      |     302.70      |
| Hybrid     |  2 Threads 1 Process  |     5.69      |      49.56      |     195.42      |
| Hybrid     |  1 Thread 2 Processes |     5.72      |      48.82      |     199.05      |
| Hybrid     | 2 Threads 2 Processes |     3.57      |      19.46      |      98.74      |
| Hybrid     |  4 Threads 1 Process  |     3.63      |      17.58      |      87.44      |
| Hybrid     |  1 Thread 4 Processes |     3.42      |      18.57      |      83.54      |
| Hybrid     | 4 Threads 2 Processes |     2.56      |      8.83       |      36.62      |
| Hybrid     | 2 Threads 4 Processes |     2.50      |      9.03       |      35.22      |
| Hybrid     |  8 Threads 1 Process  |     2.49      |      9.16       |      35.37      |
| Hybrid     |  1 Thread 8 Processes |     2.49      |      9.02       |      35.60      |

The tests were conducted with a 4-second transition at 25 frames per second (100 frames generated in total) on an AMD Ryzen 5 7535HS (6 physical cores / 12 threads), compiled using GCC with the `-O2` flag.

These results clearly show that for 2000x2000 and 5000x5000 pixel images, doubling the number of processes and/or threads cut the processing time required to generate all the cross-fading frames in half. For a 5000x5000 pixel image, the sequential algorithm's execution time (5 minutes) was reduced down to 35 seconds using parallelism.

In the case of the 800x800 pixel image, although there is an improvement when increasing the number of threads and/or processes, the execution times do not scale proportionally. This happens because, while frame generation accounts for most of the workload, there are other parts of the process that cannot be parallelized and even grow as the task is split into more pieces, such as communication overhead between processes and threads. Additionally, the total execution time depends on when all processes/threads finish running; since they do not all execute at the exact same speed, the final time is determined by the slowest thread or process.

However, even the sequential algorithm performs quite well on a small image, and for larger images the performance does scale proportionally with the number of threads and processes, so this overhead is not an issue.

Another interesting finding is that the OpenMP, MPI, and hybrid algorithms showed no significant differences in execution time, meaning that any of the three approaches is well-suited for tasks of this kind.

Overall, this project demonstrates that parallelization with OpenMP and/or MPI can achieve substantial performance gains for computationally heavy tasks like cross-fading, making it an essential technique to avoid processing times that could otherwise take hours or days.

## Repository Structure

This repository contains 4 folders, each including:
- The required libraries `stb_image.h` and `stb_image_write.h`.
- Sample images (`imagen1.jpg`, `imagen2.jpg`, `imagen3.jpg`).
- The main program, `main.c`, which must be compiled before running.

Each folder differs in how `main.c` operates:
- `Sequential` contains the cross-fading algorithm without parallelism, running 100% sequentially.
- `MPI` contains the cross-fading algorithm parallelized using MPI.
- `OpenMP` contains the cross-fading algorithm parallelized using OpenMP.
- `Hybrid MPI and OpenMP` contains the cross-fading algorithm parallelized using OpenMP and/or MPI.

## Requirements

To compile and run these programs, you need to have `GCC` and `MPI` installed.
