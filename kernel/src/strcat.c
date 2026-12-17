#include <string.h>

char* strcat(char* dest, const char* src) {
    size_t dest_len = strlen(dest);
    size_t src_len = strlen(src);
    
    // Copy src (including the '\0' at the end) to the end of dest
    memcpy(dest + dest_len, src, src_len + 1);
    
    return dest;
}