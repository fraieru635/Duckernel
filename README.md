# Duckernel
A simple kernel for a work in progress operating system
```
$$$$$$$\                      $$\                                               $$\ 
$$  __$$\                     $$ |                                              $$ |
$$ |  $$ |$$\   $$\  $$$$$$$\ $$ |  $$\  $$$$$$\   $$$$$$\  $$$$$$$\   $$$$$$\  $$ |
$$ |  $$ |$$ |  $$ |$$  _____|$$ | $$  |$$  __$$\ $$  __$$\ $$  __$$\ $$  __$$\ $$ |
$$ |  $$ |$$ |  $$ |$$ /      $$$$$$  / $$$$$$$$ |$$ |  \__|$$ |  $$ |$$$$$$$$ |$$ |
$$ |  $$ |$$ |  $$ |$$ |      $$  _$$<  $$   ____|$$ |      $$ |  $$ |$$   ____|$$ |
$$$$$$$  |\$$$$$$  |\$$$$$$$\ $$ | \$$\ \$$$$$$$\ $$ |      $$ |  $$ |\$$$$$$$\ $$ |
\_______/  \______/  \_______|\__|  \__| \_______|\__|      \__|  \__| \_______|\__|
                                                                                    
                                                                                    
```
![logo](https://www.iconsdb.com/icons/preview/white/duck-xxl.png)
### includes:
 - filesystem = FAT32
 - interrupts
 - keyboard driver
 - vga text mode driver
 - timer driver
### basic features:
 - bootloader

# Work in progress:
 - uefi
 - syscalls
# Warning:
 Suports only BIOS

# Changelog:
 - added fs structure with bin,etc,tmp
 - removed nameMalloc lib because of bugs

