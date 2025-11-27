#define _CRT_SECURE_NO_WARNINGS
#include "integral.h"
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

char* get_source_code(const char* file_name, size_t* len) {
    FILE* file = fopen(file_name, "rb");
    if (file == NULL) {
        printf("[%s:%d] Failed to open %s\n", __FILE__, __LINE__, file_name);
        exit(EXIT_FAILURE);
    }

    fseek(file, 0, SEEK_END);
    size_t length = (size_t)ftell(file);
    rewind(file);

    char* source_code = (char*)malloc(length + 1);
    fread(source_code, length, 1, file);
    source_code[length] = '\0';
    fclose(file);
    *len = length;

    return source_code;
}

void build_error(cl_program program, cl_device_id device, cl_int err) {
    if (err == CL_BUILD_PROGRAM_FAILURE) {
        size_t log_size;
        char* log;

        err = clGetProgramBuildInfo(program, device, CL_PROGRAM_BUILD_LOG, 0, NULL, &log_size);
        CHECK_ERROR(err);

        log = (char*)malloc(log_size + 1);
        err = clGetProgramBuildInfo(program, device, CL_PROGRAM_BUILD_LOG, log_size, log, NULL);
        CHECK_ERROR(err);

        log[log_size] = '\0';
        printf("Compiler error:\n%s\n", log);
        free(log);
        exit(0);
    };
}

double f(double x) {
    return (3 * x * x + 2 * x + 1);
}

double integral_seq(const int N) {
    double dx = 1.0 / (double) N;
    double sum = 0.0f;

    clock_t start = clock();
    for (int i = 0; i < N; i++)
        sum += f(i * dx) * dx;
    printf("Integral_seq\tExecution time: %lfsec\n", (float)(clock() - start) / CLOCKS_PER_SEC);

    return sum;
}

double integral_opencl(const int N) {
    /*
     * 플랫폼 탐색부터 커널 생성까지의 코드를 작성해주세요.
     */
    cl_int ciErrNum;
    double dx = 1.0 / N;
    size_t num_groups = (N + 128 - 1) / 128;
    double* result = (double*)malloc(sizeof(double) * num_groups);
    cl_platform_id platform;
    ciErrNum = clGetPlatformIDs(1, &platform, NULL); //첫번째 플랫폼을 가져온다

    cl_device_id device;
    ciErrNum = clGetDeviceIDs(platform, CL_DEVICE_TYPE_ALL, 1, &device, NULL); //첫번째 디바이스를 가져온다.

    cl_context_properties cps[3] = { CL_CONTEXT_PLATFORM,(cl_context_properties)platform,0 };

    cl_context ctx = clCreateContext(cps, 1, &device, NULL, NULL, &ciErrNum);

    cl_command_queue myqueue = clCreateCommandQueue(ctx, device, 0, &ciErrNum); //큐를 만든다.

    //cl_mem buffer_input = clCreateBuffer(ctx, CL_MEM_READ_ONLY, sizeof(int), NULL, ciErrNum); 
    cl_mem buffer_output = clCreateBuffer(ctx, CL_MEM_WRITE_ONLY, sizeof(double)*num_groups, NULL, &ciErrNum);

    //ciErrNum = clEnqueueWriteBuffer(myqueue, buffer_output, CL_TRUE, 0, sizeof(int), (void*)N, 0, NULL, NULL);

    size_t kernel_source_size;
    char* kernel_source = get_source_code("kernel.cl", &kernel_source_size);
    cl_program program = clCreateProgramWithSource(ctx, 1, (const char**)&kernel_source, &kernel_source_size, &ciErrNum);
    CHECK_ERROR(ciErrNum); //??????? 


    ciErrNum = clBuildProgram(program, 0, NULL, NULL, NULL, NULL); // 프로그램도 만든다



    cl_kernel mykernel = clCreateKernel(program, "integral", &ciErrNum); //커널

    size_t localws[1] = { 256 }; //??????
    size_t globalws[1] = { N };

    clSetKernelArg(mykernel, 0, sizeof(cl_mem), (void*)&buffer_output);
    clSetKernelArg(mykernel, 1, sizeof(double) * localws[0], (void*)NULL);
    clSetKernelArg(mykernel, 2, sizeof(int), (void*)&N);
    clSetKernelArg(mykernel, 3, sizeof(double), (void*)&dx);

    // arg 0 = outputbuffer, arg1 numgroups, arg2 N, arg3 dx
    //clSetKernelArg(mykernel, 1, sizeof(int), (void*)&buffer_output);


 

    /*
     * 여기서부터 병렬 처리를 위한 나머지 호스트 코드를 작성하세요.
     */
        
    ciErrNum = clEnqueueNDRangeKernel(myqueue, mykernel, 1, NULL, globalws, localws, 0, NULL, NULL);  //runrun!!

     /*
   * 여기서부터 병렬 처리를 위한 나머지 호스트 코드를 작성하세요.
   */

   
    clock_t start = clock();
    ciErrNum = clEnqueueReadBuffer(myqueue, buffer_output, CL_TRUE, 0, sizeof(double)*num_groups, result, 0, NULL, NULL);

    double total = 0.0; //결과를 더하는..
    for (size_t i = 0; i < num_groups; i++) {
        total += result[i];
    }

    printf("Integral_opencl\tTotal Execution time: %lfsec\n", (float)(clock() - start) / CLOCKS_PER_SEC);

    return total;
}