#include <blib.h>

size_t strlen(const char *s) {
	size_t len=0;
	while(s[len]!='\0'){
		len++;
	}
	return len;
}

char *strcpy(char *dst, const char *src) {
    char *res = dst;
    while ((*dst++ = *src++))
        ;
    return res;
}

char *strncpy(char *dst, const char *src, size_t n) {
    char *res = dst;
    while (*src && n--) {
        *dst++ = *src++;
    }
    *dst = '\0';
    return res;
}

int strcmp(const char *str1, const char *str2) {
    while (*str1 && (*str1 == *str2)) {
        str1++;
        str2++;
    }
    return *(unsigned char *)str1 - *(unsigned char *)str2;
}

int strncmp(const char *s1, const char *s2, size_t n) {
    while (n--) {
        if (*s1 != *s2) {
            return *s1 - *s2;
        }
        if (*s1 == 0) {
            break;
        }
        s1++;
        s2++;
    }
    return 0;
}

char *strcat(char *dst, const char *src) {
    size_t len1=strlen(dst);
    char *res=dst+len1;
    while((*res++=*src++)){
	    ;
    }
    return dst;

}

char *strncat(char *dst, const char *src, size_t n){
    size_t len1=strlen(dst);
    char *res=dst+len1;
    while(*src&&n--){
	*res++=*src++;
    }
    *res='\0';
    return dst;

}

char *strchr(const char *str, int character){
    while (*str != '\0') {
        if (*str == (char)character) {
            return (char *)str;
        }
        str++;
    }

    return NULL;
}

char* strsep(char** stringp, const char* delim){
    if(*stringp==NULL){
	    return NULL;
    }
    size_t min=strlen(*stringp);
    while(*delim!='\0'){
	    char *new=strchr(*stringp,*delim);
	    if(new!=NULL){
	    	size_t temp=new-*stringp;
	    	if(temp<min){
		    min=temp;
		}
	    }
	    delim++;
     }
	char* res=*stringp;
	if(min!=strlen(*stringp)){
		*(res+min)='\0';
		*stringp=res+min+1;
		return res;
	}
	*stringp=NULL;
	return res;
}


void *memset(void *s, int c, size_t n) {
    unsigned char *p = s;
    while (n--) {
        *p++ = (unsigned char)c;
    }
    return s;
}

void *memcpy(void *out, const void *in, size_t n) {
    char *csrc = (char *)in;
    char *cdst = (char *)out;
    for (size_t i = 0; i < n; i++) {
        cdst[i] = csrc[i];
    }
    return out;
}

int memcmp(const void *s1, const void *s2, size_t n) {
    const unsigned char *p1 = s1, *p2 = s2;
    while (n--) {
        if (*p1 != *p2) {
            return *p1 - *p2;
        }
        p1++, p2++;
    }
    return 0;
}
