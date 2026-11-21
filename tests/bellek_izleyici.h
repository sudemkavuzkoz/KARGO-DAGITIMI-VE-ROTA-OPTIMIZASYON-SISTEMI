#ifndef BELLEK_IZLEYICI_H
#define BELLEK_IZLEYICI_H

#include <stddef.h>
#include <stdlib.h>

void *iz_malloc(size_t boyut, const char *dosya, int satir);
void *iz_calloc(size_t adet, size_t boyut, const char *dosya, int satir);
void *iz_realloc(void *ptr, size_t yeni_boyut, const char *dosya, int satir);
void  iz_free(void *ptr, const char *dosya, int satir);

int   bellek_rapor_yazdir(void);

#if defined(BELLEK_DENETIM) && !defined(BELLEK_IZLEYICI_IC)
#define malloc(s)       iz_malloc((s), __FILE__, __LINE__)
#define calloc(n, s)    iz_calloc((n), (s), __FILE__, __LINE__)
#define realloc(p, s)   iz_realloc((p), (s), __FILE__, __LINE__)
#define free(p)         iz_free((p), __FILE__, __LINE__)
#endif

#endif /* BELLEK_IZLEYICI_H */
