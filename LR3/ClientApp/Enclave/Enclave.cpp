#include "Enclave_t.h"

#include "sgx_trts.h"

#include <string.h>

const char* secrets[3] = {
    "Secret_1: User1_Password123",
    "Secret_2: User2_AdminToken_99",
    "Secret_3: User3_CreditCard_0000"
};

void get_secret_enclave(int id, char* output_buf, size_t len) {
    if (id >= 0 && id < 3) {
        strncpy(output_buf, secrets[id], len - 1);
        output_buf[len - 1] = '\0';
    }
    else {
        strncpy(output_buf, "Внимание: Запись не найдена!", len - 1);
        output_buf[len - 1] = '\0';
    }
}