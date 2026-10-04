#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <time.h>
#include <openssl/evp.h>

#include "utils.h"
#include "cJSON.h"




//映射日誌級別到字符串
static const char* level_strings[] = {
    "INFO ",
    "WARN ",
    "ERROR"
};
static LogCallback callback = NULL;

void ucs_log_set_callback(LogCallback new_callback) {
    callback = new_callback;
}

void ucs_log(const char *log_file_path, LogLevel level, const char *module, const char *format, ...) {
    
    FILE *file = fopen(log_file_path, "a");
    if (file == NULL) {
        perror(_("failed to open log file"));
        return;
    }

    //獲取當前系統時間
    time_t now = time(NULL);
    struct tm *t = localtime(&now);
    char time_str[26];
    strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", t);

    //前綴信息      時間  等級  模組
    fprintf(file, "[%s][%s][%s]  ", time_str, level_strings[level], module);

    //處理動態參數
    va_list args;
    va_start(args, format);
    va_list callback_args;
    va_copy(callback_args, args);
    vfprintf(file, format, args); //寫入文件
    va_end(args);
    
    if (callback != NULL && Command_line_output == 1) {
        LogMessage message;
        snprintf(message.timestamp, sizeof(message.timestamp), "%s", time_str);
        message.level = level;
        snprintf(message.module, sizeof(message.module), "%s", module);
        vsnprintf(message.message, sizeof(message.message), format, callback_args);
        va_end(callback_args);
        callback(&message);
    }
    
    
    
    //刷新緩衝區
    fprintf(file, "\n");    
    fflush(file);    
    fclose(file);
}

int calculate_file_sha256(const char *file_path, char *output_buffer, size_t output_buffer_size) {

    if(output_buffer_size < 65) {
        fprintf(stderr, _("Output buffer is too small for SHA-256 hash\n"));
        return -1;
    }
    if (file_path == NULL || output_buffer == NULL) {
        fprintf(stderr, _("Invalid input parameters for SHA-256 hash calculation\n"));
        return -1;
    }


    FILE *file = fopen(file_path, "rb"); //open the file in binary mode
    if (file == NULL) {
        perror(_("failed to open file for hash calculation"));
        return -1;
    }

    // Initialize OpenSSL's SHA-256 context
    EVP_MD_CTX *md_ctx = EVP_MD_CTX_new();
    if (md_ctx == NULL) {
        fclose(file);
        return -1;
    }

    // Initialize the SHA-256 digest
    if (EVP_DigestInit_ex(md_ctx, EVP_sha256(), NULL) != 1) {
        EVP_MD_CTX_free(md_ctx);
        fclose(file);
        return -1;
    }

    // Read the file in chunks and update the hash
    char buffer[4096];
    size_t bytes_read;
    while ((bytes_read = fread(buffer, 1, sizeof(buffer), file)) > 0) {
        if (EVP_DigestUpdate(md_ctx, buffer, bytes_read) != 1) {
            EVP_MD_CTX_free(md_ctx);
            fclose(file);
            return -1;
        }
    }
    if (ferror(file)) {
        EVP_MD_CTX_free(md_ctx);
        fclose(file);
        return -1;
    }

    // Finalize the hash and get the result
    unsigned char hash[EVP_MAX_MD_SIZE];
    unsigned int hash_len;
    if (EVP_DigestFinal_ex(md_ctx, hash, &hash_len) != 1) {
        EVP_MD_CTX_free(md_ctx);
        fclose(file);
        return -1;
    }


    // Free the OpenSSL context and close the file
    EVP_MD_CTX_free(md_ctx);
    fclose(file);

    // Convert the hash to a hexadecimal string
    for (unsigned int i = 0; i < hash_len; i++) {
        sprintf(&output_buffer[i * 2], "%02x", hash[i]);
    }
    output_buffer[hash_len * 2] = '\0'; // Null-terminate the string



    return 0;
}




