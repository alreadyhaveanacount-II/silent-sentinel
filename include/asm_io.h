#include <stdio.h>
typedef unsigned int uint64_t __attribute__((mode(DI)));
typedef unsigned int uint16_t __attribute__((mode(HI)));
typedef unsigned int uint32_t __attribute__((mode(SI)));
typedef unsigned int uint8_t __attribute__((mode(QI)));

void* simple_create_file(void* ntcreatefile) {
    void* final_handle;
    int status_result;

    char object_attributes[48];

    char ustr[16] = { 0 };
    wchar_t* filepath = L"\\??\\C:\\Users\\Public\\log.txt";

    ((uint16_t*)ustr)[0] = 54;
    ((uint16_t*)ustr)[1] = 56;
    ((uint64_t*)ustr)[1] = (uint64_t)filepath; 

    char obj_attr[48] = {0}; // Zera tudo primeiro

    ((uint32_t*)obj_attr)[0] = 48;                 // Offset 0: Length
    ((uint64_t*)obj_attr)[1] = 0;                  // Offset 8: RootDirectory
    ((uint64_t*)obj_attr)[2] = (uint64_t)ustr;     // Offset 16: ObjectName
    *(uint32_t*)(&obj_attr[24]) = 0x00000040;       // Offset 24: Attributes


    char io_status[16] = {0};

    __asm__ __volatile__ (
        "subq $96, %%rsp\n\t"          // Alinhamento de 16 bytes

        // Carrega os 4 primeiros argumentos nos registradores fixos da ABI x64
        "movq %[phandle_addr], %%rcx\n\t"
        "movq $0xC0100000, %%rdx\n\t"  // Direto como valor imediato
        "movq %[obj_ptr], %%r8\n\t"
        "movq %[status_ptr], %%r9\n\t"

        // Parâmetros extras na pilha usando valores imediatos onde possível
        "movq $0, 32(%%rsp)\n\t"       // AllocationSize
        "movq $0x80, 40(%%rsp)\n\t"    // FileAttributes
        "movq $0x01, 48(%%rsp)\n\t"    // ShareAccess
        "movq $0x05, 56(%%rsp)\n\t"    // CreateDisposition (Overwrite If)
        "movq $0x20, 64(%%rsp)\n\t"    // CreateOptions
        "movq $0, 72(%%rsp)\n\t"       // EaBuffer
        "movq $0, 80(%%rsp)\n\t"       // EaLength

        "call *%[addr]\n\t"
        
        "addq $96, %%rsp\n\t"
        : "=a" (status_result)
        : [phandle_addr] "r" (&final_handle),
          [obj_ptr] "r" (obj_attr),
          [status_ptr] "r" (io_status),
          [addr] "r" (ntcreatefile)
        : "rcx", "rdx", "r8", "r9", "r10", "r11", "memory"
    );

    return final_handle;
}

void simple_write_file(void* ntwritefile, void* file_handle, char* buffer, long long buff_size) {
    char io_status[16] = {0};
    int status_result;

    __asm__ __volatile__ (
        "subq $80, %%rsp\n\t"          // 32 (shadow) + 40 (5 args extras) + 8 (align)
        
        // 4 primeiros (Registradores)
        "movq %[handle], %%rcx\n\t"    // Arg 1: FileHandle
        "xorq %%rdx, %%rdx\n\t"        // Arg 2: Event (NULL)
        "xorq %%r8, %%r8\n\t"          // Arg 3: ApcRoutine (NULL)
        "xorq %%r9, %%r9\n\t"          // Arg 4: ApcContext (NULL)

        // 5 restantes na Pilha
        "movq %[status], 32(%%rsp)\n\t" // Arg 5: IoStatusBlock
        "movq %[buf], 40(%%rsp)\n\t"    // Arg 6: Buffer
        "movq %[size], 48(%%rsp)\n\t"   // Arg 7: Length
        "movq $0, 56(%%rsp)\n\t"        // Arg 8: ByteOffset (NULL = Sequencial)
        "movq $0, 64(%%rsp)\n\t"        // Arg 9: Key (NULL)

        "call *%[addr]\n\t"
        
        "addq $80, %%rsp\n\t"
        : "=a" (status_result)
        : [handle] "r" (file_handle),
          [status] "r" (io_status),
          [buf] "r" (buffer),
          [size] "r" (buff_size),
          [addr] "r" (ntwritefile)
        : "rcx", "rdx", "r8", "r9", "r10", "r11", "memory"
    );
}