#define SUPERPAGE_SIZE (2*1024*1024)   // 2 MB

void superinit(void);
char* superalloc(void);
void superfree(char *pa);

