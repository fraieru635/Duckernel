#include <system.h>
int cursor = 0;

volatile uint8_t *vga = (volatile uint8_t *)0xB8000;
void put_char(char c,unsigned long color){
    if(c == '\n'){
        newline();
    }
    else{
        vga[cursor * 2] = c;
        vga[cursor *2 + 1] = color;
        cursor++;
    }
}
void print_string(const char *s, unsigned long color){
    for(int i = 0;s[i] != '\0';i++){
        put_char(s[i],color);
    }
}
void newline(){
    cursor = (cursor / 80 + 1) * 80;

}
void delete_char(){
    cursor--;
    put_char(' ',white);
    cursor--;
}
void clear(){
    cursor = 80*25;
    
    for(int i = 80 * 25;i != 0;i--){
        cursor--;
        put_char(' ',white);
        cursor--;
    }
    cursor = 0;
}
void outchar(int c){
    put_char((char)c,white);
}