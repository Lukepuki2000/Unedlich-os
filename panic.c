/*
 *  UNENDLICH Kernel - panic.c
 *  Copyright (c) 2025 Luke Eckardt
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

 /*
  * This function is used throughout the kernel (including mm and fs)
  * to indicate a major problem.
  */

#include <stdarg.h>
#include <kernel/kernel.h>

asmlinkage void sys_sync(void); /* actually returns int */

extern int vsprintf(char* buf, const char* fmt, va_list args);

NORET_TYPE void panic(const char* fmt, ...)
{
    static char buf[1024];
    va_list args;

    va_start(args, fmt);
    vsprintf(buf, fmt, args);
    va_end(args);

    // Ensure null termination just in case
    buf[1023] = '\0';

    printk(KERN_EMERG "Kernel panic: %s\n", buf);

    if (current == task[0])
        printk(KERN_EMERG "In swapper task - not syncing\n");
    else
        sys_sync();

    while (1) { /* Halt */ }
}

