// SPDX-License-Identifier: Apache-2.0
// The few library functions the firmware needs, for clang on a Cortex-M0. Copyright 2026 The KITSUNE Project
#include <stddef.h>
#include <stdint.h>
#define NB __attribute__((no_builtin,used))
NB void *memcpy(void *restrict d,const void *restrict s,size_t n){uint8_t *a=d;const uint8_t *b=s;while(n--)*a++=*b++;return d;}
NB void *memmove(void *d,const void *s,size_t n){uint8_t *a=d;const uint8_t *b=s;if(a<=b)while(n--)*a++=*b++;else while(n--)a[n]=b[n];return d;}
NB void *memset(void *d,int c,size_t n){uint8_t *a=d;while(n--)*a++=(uint8_t)c;return d;}
NB int memcmp(const void *x,const void *y,size_t n){const uint8_t *a=x,*b=y;for(;n--;a++,b++)if(*a!=*b)return *a-*b;return 0;}
NB size_t strlen(const char *s){const char *p=s;while(*p)p++;return (size_t)(p-s);}
NB int strcmp(const char *a,const char *b){while(*a&&*a==*b)a++,b++;return (uint8_t)*a-(uint8_t)*b;}
NB int strncmp(const char *a,const char *b,size_t n){for(;n;n--,a++,b++){if(*a!=*b)return (uint8_t)*a-(uint8_t)*b;if(!*a)break;}return 0;}
NB char *strcpy(char *d,const char *s){char *r=d;while((*d++=*s++));return r;}
NB char *strncpy(char *d,const char *s,size_t n){size_t i=0;for(;i<n&&s[i];i++)d[i]=s[i];for(;i<n;i++)d[i]=0;return d;}
NB char *strcat(char *d,const char *s){char *r=d;while(*d)d++;while((*d++=*s++));return r;}
NB void __aeabi_memset(void*d,size_t n,int c){memset(d,c,n);}
NB void __aeabi_memclr(void*d,size_t n){memset(d,0,n);}
void __aeabi_memset4(void*,size_t,int) __attribute__((alias("__aeabi_memset")));
void __aeabi_memset8(void*,size_t,int) __attribute__((alias("__aeabi_memset")));
void __aeabi_memclr4(void*,size_t) __attribute__((alias("__aeabi_memclr")));
void __aeabi_memclr8(void*,size_t) __attribute__((alias("__aeabi_memclr")));
void __aeabi_memcpy(void*,const void*,size_t) __attribute__((alias("memcpy")));
void __aeabi_memcpy4(void*,const void*,size_t) __attribute__((alias("memcpy")));
void __aeabi_memmove(void*,const void*,size_t) __attribute__((alias("memmove")));
void __aeabi_memmove4(void*,const void*,size_t) __attribute__((alias("memmove")));
// quotient in r0, remainder in r1
NB uint64_t mini_udm(uint32_t n,uint32_t d){uint32_t q=0,r=0;if(!d)return 0;for(int i=31;i>=0;i--){r=r<<1|(n>>i&1);q<<=1;if(r>=d){r-=d;q|=1;}}return (uint64_t)r<<32|q;}
NB uint64_t mini_sdm(int32_t n,int32_t d){uint64_t v=mini_udm(n<0?-(uint32_t)n:(uint32_t)n,d<0?-(uint32_t)d:(uint32_t)d);uint32_t q=(uint32_t)v,r=(uint32_t)(v>>32);if((n<0)!=(d<0))q=-q;if(n<0)r=-r;return (uint64_t)r<<32|q;}
__asm(".thumb\n.global __aeabi_uidivmod\n.global __aeabi_uidiv\n.global __aeabi_idivmod\n.global __aeabi_idiv\n"
".thumb_func\n__aeabi_uidivmod:\n.thumb_func\n__aeabi_uidiv:\npush {r4,lr}\nbl mini_udm\npop {r4,pc}\n"
".thumb_func\n__aeabi_idivmod:\n.thumb_func\n__aeabi_idiv:\npush {r4,lr}\nbl mini_sdm\npop {r4,pc}\n");
NB int abs(int x){return x<0?-x:x;}
