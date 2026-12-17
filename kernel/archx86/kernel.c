#include <system.h>
#include <stdint.h>
#include <string.h>
#include "fat.h"
int fs_init();


char buffer[84];
int kb = 0;
int len = 0;

void main(){
    print_string("duckernel\n",yellow);
    gdt_install();
    idt_install();
    isrs_install();
    irq_install();
    keyboard_install();
    timer_install();
    __asm__ __volatile__ ("sti");
    if (fs_init()){
        print_string("\nFAT: filesystem mounted!",green);

    }
    else{
        print_string("\nFAT: filesystem mount failed",red);
    }
    put_char('\n',white);
    clear();

    
}