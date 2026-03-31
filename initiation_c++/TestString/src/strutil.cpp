// strutil.cpp
#include "strutil.h"
#include "iostream"

namespace pr {

size_t length(const char* s) {
    size_t res = 0;
    for (const char* c = s; *c; ++c){
        ++res;
    }
    return res;
}

char* newcopy(const char* s) {
    size_t len = length(s);
    char* res = new char[len+1];

    for (int i = 0; i<=len; ++i){
        res[i] = s[i];
    }

    return res;
}

int cmp_loop (size_t l, const char* a, const char* b, int len_cmp){
    int diff;
    for (int i = 0; i<l; ++i){
            diff = a[i] - b[i];
            if (diff != 0){
                return diff;
            }
        }
    return len_cmp;
}

int compare(const char* a, const char* b) {
    size_t l_a = length(a);
    size_t l_b = length(b);
    int diff;

    if (l_a < l_b){
        return cmp_loop(l_a, a, b, -1);
    }else{
        if (l_a > l_b){
            return cmp_loop(l_b, a, b, 1);
        }else{
            return cmp_loop(l_a, a, b, 0);
        }
    }
}

char* newcat(const char* a, const char* b){
    int la = length(a);
    int lb = length(b);
    char* res = new char[la+lb+1];

    for (int i = 0; i<la; ++i){
        res[i] = a[i];
    }
    for (int i = 0; i<lb; ++i){
        res[la+i] = b[i];
    }
    res[la+lb] = '\0';
    return res;
}

}
