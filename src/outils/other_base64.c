#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "../Phase1/phase1.h"

static char encoding_table[] = {'A', 'B', 'C', 'D', 'E', 'F', 'G', 'H',
                                'I', 'J', 'K', 'L', 'M', 'N', 'O', 'P',
                                'Q', 'R', 'S', 'T', 'U', 'V', 'W', 'X',
                                'Y', 'Z', 'a', 'b', 'c', 'd', 'e', 'f',
                                'g', 'h', 'i', 'j', 'k', 'l', 'm', 'n',
                                'o', 'p', 'q', 'r', 's', 't', 'u', 'v',
                                'w', 'x', 'y', 'z', '0', '1', '2', '3',
                                '4', '5', '6', '7', '8', '9', '+', '/'}; // 64 caractères
static uint8_t decoding_table[256];
static int decoding_table_initialized = 0;
static int mod_table[] = {0, 2, 1};

void build_decoding_table() {
    memset(decoding_table, 0xff, sizeof(decoding_table));

    for (int i = 0; i < 64; i++)
        decoding_table[(unsigned char) encoding_table[i]] = i;

    decoding_table_initialized = 1;
}

//ajout de decoding_table = null
void base64_cleanup() {
    memset(decoding_table, 0, sizeof(decoding_table));
    decoding_table_initialized = 0;
}

char *base64_encode(const unsigned char *data,
                    size_t input_length,
                    size_t *output_length) {

    if (output_length == NULL || (input_length > 0 && data == NULL) ||
        input_length > SIZE_MAX - 2)
        return NULL;

    size_t groupes = (input_length + 2) / 3;
    if (groupes > (SIZE_MAX - 1) / 4)
        return NULL;

    *output_length = 4 * groupes;
    char *encoded_data = malloc(*output_length + 1);
    if (encoded_data == NULL) return NULL;

    size_t i = 0;
    size_t j = 0;
    while (i < input_length) {

        uint32_t octet_a = i < input_length ? (unsigned char)data[i++] : 0;
        uint32_t octet_b = i < input_length ? (unsigned char)data[i++] : 0;
        uint32_t octet_c = i < input_length ? (unsigned char)data[i++] : 0;

        uint32_t triple = (octet_a << 0x10) + (octet_b << 0x08) + octet_c;

        encoded_data[j++] = encoding_table[(triple >> 3 * 6) & 0x3F];
        encoded_data[j++] = encoding_table[(triple >> 2 * 6) & 0x3F];
        encoded_data[j++] = encoding_table[(triple >> 1 * 6) & 0x3F];
        encoded_data[j++] = encoding_table[(triple >> 0 * 6) & 0x3F];
    }

    for (int i = 0; i < mod_table[input_length % 3]; i++)
        encoded_data[*output_length - 1 - i] = '=';

    encoded_data[*output_length] = '\0';
    return encoded_data;
}


unsigned char *base64_decode(const char *data,
                             size_t input_length,
                             size_t *output_length) {

    if (output_length == NULL || (input_length > 0 && data == NULL))
        return NULL;

    if (input_length % 4 != 0) return NULL;

    if (input_length == 0) {
        *output_length = 0;
        return calloc(1, 1);
    }

    if (!decoding_table_initialized) build_decoding_table();

    size_t padding = 0;
    if (data[input_length - 1] == '=') padding++;
    if (data[input_length - 2] == '=') padding++;

    for (size_t i = 0; i < input_length; i += 4) {
        int dernierGroupe = i + 4 == input_length;
        unsigned char a = (unsigned char)data[i];
        unsigned char b = (unsigned char)data[i + 1];
        unsigned char c = (unsigned char)data[i + 2];
        unsigned char d = (unsigned char)data[i + 3];

        if (decoding_table[a] == 0xff || decoding_table[b] == 0xff ||
            (c == '=' && (!dernierGroupe || d != '=')) ||
            (c != '=' && decoding_table[c] == 0xff) ||
            (d != '=' && decoding_table[d] == 0xff) ||
            (c == '=' && padding != 2) ||
            (d == '=' && !dernierGroupe))
            return NULL;
    }

    *output_length = input_length / 4 * 3 - padding;

    unsigned char *decoded_data = malloc(*output_length > 0 ? *output_length : 1);
    if (decoded_data == NULL) return NULL;

    size_t j = 0;
    for (size_t i = 0; i < input_length;) {

        unsigned char a = (unsigned char)data[i++];
        unsigned char b = (unsigned char)data[i++];
        unsigned char c = (unsigned char)data[i++];
        unsigned char d = (unsigned char)data[i++];

        uint32_t sextet_a = decoding_table[a];
        uint32_t sextet_b = decoding_table[b];
        uint32_t sextet_c = c == '=' ? 0 : decoding_table[c];
        uint32_t sextet_d = d == '=' ? 0 : decoding_table[d];

        uint32_t triple = (sextet_a << 3 * 6)
        + (sextet_b << 2 * 6)
        + (sextet_c << 1 * 6)
        + (sextet_d << 0 * 6);

        if (j < *output_length) decoded_data[j++] = (triple >> 2 * 8) & 0xFF;
        if (j < *output_length) decoded_data[j++] = (triple >> 1 * 8) & 0xFF;
        if (j < *output_length) decoded_data[j++] = (triple >> 0 * 8) & 0xFF;
    }

    return decoded_data;
}
