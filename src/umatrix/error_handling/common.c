// SPDX-License-Identifier: MIT
// Copyright (c) 2026 suacayipkisi

#include "common.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>

#ifndef UM_ERROR_BUF_SIZE
#define UM_ERROR_BUF_SIZE 512
#endif

#if defined(_MSC_VER)
    #define UM_THREAD_LOCAL __declspec(thread)
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 202311L
    #define UM_THREAD_LOCAL thread_local
#elif defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
    #define UM_THREAD_LOCAL _Thread_local
#elif defined(__GNUC__) || defined(__clang__)
    #define UM_THREAD_LOCAL __thread
#else
    #define UM_THREAD_LOCAL
#endif

static UM_THREAD_LOCAL char um_last_error_buf[UM_ERROR_BUF_SIZE] = "";
static UM_THREAD_LOCAL Um_Status um_last_error_status = UM_OK;
static void um_error_handler_abort(Um_Status status,
    const char *category, const char *func,
    const char *file, int line, const char *msg
);

static Um_Error_Handler *um_active_handler = um_error_handler_abort;

const char *um_strerror(Um_Status status){
    switch (status) {
        case UM_OK:                 return "OK";
        case UM_ERR_NULL_PTR:       return "NULL pointer";
        case UM_ERR_DIM_MISMATCH:   return "dimension mismatch";
        case UM_ERR_NOT_SQUARE:     return "matrix is not square";
        case UM_ERR_OUT_OF_BOUNDS:  return "index out of bounds";
        case UM_ERR_SINGULAR:       return "singular matrix";
        case UM_ERR_OOM:            return "out of memory";
        case UM_ERR_MATH:           return "math error";
        case UM_ERR_LOGICAL:        return "logical error";
        case UM_ERR_INIT:           return "init_function error";
        case UM_ERR_RESERVE:        return "reserve_function error";
        case UM_ERR_FREENULL:       return "freenull_function error";
        case UM_ERR_REUSABLE:       return "reusable_function error";
        case UM_ERR_COPY:           return "copy_function error";
        case UM_ERR_SET_VAL:        return "set_val_function error";
    }
    return "unknown error";
}

static void um_error_handler_abort(Um_Status status,
    const char *category, const char *func,
    const char *file, int line, const char *msg
){
    fprintf(stderr, "[UMATRIX][%s] %s (%s:%d) [%s]: %s\n",
            category, func, file, line, um_strerror(status), msg);
    abort();
}

static void um_error_handler_log(Um_Status status,
    const char *category, const char *func,
    const char *file, int line, const char *msg
){
    fprintf(stderr, "[UMATRIX][%s] %s (%s:%d) [%s]: %s\n",
            category, func, file, line, um_strerror(status), msg);
}

static void um_error_handler_silent(Um_Status status,
    const char *category, const char *func,
    const char *file, int line, const char *msg
){
    (void)status;
    (void)category;
    (void)func;
    (void)file;
    (void)line;
    (void)msg;
}

void um_set_error_mode(Um_Error_Mode mode){
    switch (mode) {
        case UM_ERROR_MODE_ABORT:
            um_active_handler = um_error_handler_abort;
            return;
        case UM_ERROR_MODE_LOG:
            um_active_handler = um_error_handler_log;
            return;
        case UM_ERROR_MODE_SILENT:
            um_active_handler = um_error_handler_silent;
            return;
    }
    um_active_handler = um_error_handler_abort;
}

void um_set_error_handler(Um_Error_Handler *handler){
    um_active_handler = (handler != NULL) ? handler : um_error_handler_abort;
}

Um_Error_Handler *um_get_error_handler(void){
    return um_active_handler;
}

Um_Status um_get_last_status(void){
    return um_last_error_status;
}

const char *um_get_last_error(void){
    return um_last_error_buf;
}

void um_clear_error(void){
    um_last_error_status = UM_OK;
    um_last_error_buf[0] = '\0';
}

void um_report_error(Um_Status status, const char *category, const char *func,
                     const char *file, int line, const char *fmt, ...){
    va_list args;
    va_start(args, fmt);
    vsnprintf(um_last_error_buf, sizeof(um_last_error_buf), fmt, args);
    va_end(args);

    um_last_error_status = status;

    if (um_active_handler != NULL) {
        um_active_handler(status,
            category, func,
            file, line, um_last_error_buf
        );
    }
}
