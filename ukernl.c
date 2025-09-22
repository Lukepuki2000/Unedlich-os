#include <stdint.h>
#include <stddef.h>

#define VGA_TEXTBUF 0xB8000
#define NVIDIA_VENDOR_ID 0x10DE

// bn Syscalls
enum Syscall {
    SYS_READ = 0,
    SYS_WRITE = 1,
    SYS_OPEN = 2,
    SYS_CLOSE = 3,
    SYS_STAT = 4,
    SYS_FORK = 5,
    SYS_EXECVE = 6,
    SYS_EXIT = 7,
    SYS_WAITPID = 8,
    SYS_GETPID = 9,
    SYS_MMAP = 10,
    SYS_MUNMAP = 11,
    SYS_BRK = 12,
    SYS_CHDIR = 13,
    SYS_GETCWD = 14,
    SYS_DUP = 15,
    SYS_DUP2 = 16,
    SYS_PIPE = 17,
    SYS_IOCTL = 18,
    SYS_KILL = 19,
    SYS_ALARM = 20,
    SYS_NANOSLEEP = 21,
    SYS_GETUID = 22,
    SYS_GETGID = 23,
    SYS_SETPGID = 24,
    SYS_UNAME = 25,
    SYS_MKDIR = 26,
    SYS_RMDIR = 27,
    SYS_LINK = 28,
    SYS_UNLINK = 29,
    SYS_SYMLINK = 30,
    SYS_READLINK = 31,
    SYS_CHMOD = 32,
    SYS_CHOWN = 33,
    SYS_MOUNT = 34,
    SYS_UMOUNT = 35,
    SYS_GETTIMEOFDAY = 36,
    SYS_SELECT = 37,
    SYS_POLL = 38
    // ... weitere falls nötig
};
// VGA-Ausgabe
static void kprint(const char* str) {
    volatile char* vga = (volatile char*)VGA_TEXTBUF;
    static int offset = 0;
    while(*str) { vga[offset++] = *str++; vga[offset++] = 0x07; }
}

// Hilfsfunktion: Hex ausgeben
static void kprint_hex(uint32_t val) {
    char hex[9];
    for(int i = 0; i < 8; i++) {
        int nib = (val >> (28 - i*4)) & 0xF;
        hex[i] = (nib < 10) ? ('0'+nib) : ('A'+nib-10);
    }
    hex[8] = '\0';
    kprint(hex);
}

// Minimaler PCI-Leser
static inline void outl(uint16_t port, uint32_t val) {
    __asm__ volatile ("outl %0, %1" : : "a"(val), "Nd"(port));
}
static inline uint32_t inl(uint16_t port) {
    uint32_t ret;
    __asm__ volatile ("inl %1, %0" : "=a"(ret) : "Nd"(port));
    return ret;
}
static uint32_t pci_read_dword(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset) {
    uint32_t address = (uint32_t)((bus << 16) | (slot << 11) |
                     (func << 8) | (offset & 0xFC) | 0x80000000);
    outl(0xCF8, address);
    return inl(0xCFC);
}
static uint16_t pci_read_word(uint8_t bus, uint8_t slot, uint8_t func, uint8_t offset) {
    uint32_t data = pci_read_dword(bus, slot, func, offset & 0xFC);
    return (uint16_t)((data >> ((offset & 2) * 8)) & 0xFFFF);
}

// GPU-Erkennung
static void gpu_init(void) {
    for(int bus=0; bus<256; bus++) {
        for(int slot=0; slot<32; slot++) {
            uint16_t vendor = pci_read_word(bus, slot, 0, 0x00);
            if(vendor == NVIDIA_VENDOR_ID) {
                uint16_t device = pci_read_word(bus, slot, 0, 0x02);
                kprint("[GPU] NVIDIA erkannt: DeviceID 0x");
                kprint_hex(device);
                kprint("\n");
            }
        }
    }
}

// Dummy Syscall-Handler
int syscall(int n, void* arg1, void* arg2, void* arg3) {
    switch(n) {
        case SYS_WRITE:
            kprint((const char*)arg1);
            return 0;
        case SYS_EXECVE:
            kprint("[UNENDLICH] BusyBox Shell gestartet\n");
            return 0;
        case SYS_FORK:
        case SYS_EXIT:
            return 0;
        default:
            return -1;
    }
}

// Kernel Entry
void kmain(void) {
    syscall(SYS_WRITE, "[UNENDLICH] Kernel gestartet\n", NULL, NULL);

    // Treiber starten
    gpu_init(); // GTX 970 + RTX 3090 erkennen

    // BusyBox init
    syscall(SYS_EXECVE, "/bin/sh", NULL, NULL);

    while(1) { /* Idle Loop */ }
}
