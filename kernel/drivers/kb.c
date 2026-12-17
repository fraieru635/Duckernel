#include <system.h>
#include <string.h>
/* US layout, PS/2 scancode set 1. 0 = no character. */
static const char normal[0x3A] = {
    0,  27, '1','2','3','4','5','6','7','8','9','0','-','=','\b','\t',
    'q','w','e','r','t','y','u','i','o','p','[',']','\n', 0,
    'a','s','d','f','g','h','j','k','l',';','\'','`', 0,'\\',
    'z','x','c','v','b','n','m',',','.','/', 0,'*', 0,' '
};
static const char shifted[0x3A] = {
    0,  27, '!','@','#','$','%','^','&','*','(',')','_','+','\b','\t',
    'Q','W','E','R','T','Y','U','I','O','P','{','}','\n', 0,
    'A','S','D','F','G','H','J','K','L',':','"','~', 0,'|',
    'Z','X','C','V','B','N','M','<','>','?', 0,'*', 0,' '
};

#define KBD_BUF 64
static char buf[KBD_BUF];
static volatile int head = 0, tail = 0;
static int shift = 0, caps = 0, ext = 0;

void keyboard_handler(struct regs *r)
{
    (void)r;
    unsigned char sc = inportb(0x60);

    if (sc == 0xE0) { ext = 1; return; }     /* extended key: skip its 2nd byte */
    if (ext)        { ext = 0; return; }

    int release = sc & 0x80;
    sc &= 0x7F;

    if (sc == 0x2A || sc == 0x36) { shift = !release; return; }
    if (release) return;
    if (sc == 0x3A) { caps = !caps; return; }
    if (sc >= 0x3A) return;

    char c = shift ? shifted[sc] : normal[sc];
    if (caps) {
        if (c >= 'a' && c <= 'z') c -= 32;
        else if (c >= 'A' && c <= 'Z') c += 32;
    }
    if (!c) return;

    int next = (head + 1) % KBD_BUF;
    if (next != tail) { buf[head] = c; head = next; }
}

void keyboard_install(void)
{
    irq_install_handler(1, keyboard_handler);
}

char keyboard_getchar(void)
{
    while (head == tail)
        __asm__ __volatile__ ("hlt");
    char c = buf[tail];
    tail = (tail + 1) % KBD_BUF;
    return c;
}