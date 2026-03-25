#define ROR13(x) (((x) >> 13) | ((x) << (32 - 13)))

typedef unsigned int uint64_t __attribute__((mode(DI)));
typedef unsigned int uint32_t __attribute__((mode(SI)));
typedef unsigned int uint16_t __attribute__((mode(HI)));
typedef unsigned int uint8_t __attribute__((mode(QI)));

typedef struct {
    void* DLLBase;
    void* ExportTable;
    void* ExitProcess;
    void* LoadLibraryA;
    void* GetProcAddress;
    void* ConsoleHandle;
} PEB_Scavenger;

uint32_t ror13_string(uint16_t* name, uint16_t length) {
    uint32_t acc = 0;

    for(uint16_t i=0; i < length; i++) {
        acc = ROR13(acc);
        acc += name[i];
    }

    return acc;
}

uint32_t ror13_ascii(uint8_t* name) {
    uint32_t acc = 0;
    uint16_t indx = 0;

    while(1) {
        unsigned char curr = name[indx];

        if(curr == 0) return acc;

        acc = ROR13(acc);
        acc += curr;

        indx++;
    }
}

void* find_kernel32(void* dll_list_ptr) {
    uint16_t* name_buffer;
    uint16_t stringlen;

    __asm__ __volatile__ (
        "movq 0x60(%2), %0\n" // BaseDllName.Buffer
        "movw 0x58(%2), %1"    // BaseDllName.Length
        : "=r" (name_buffer), "=r" (stringlen)
        : "r" (dll_list_ptr)
    );

    if(ror13_string(name_buffer, stringlen >> 1) == 0x6E2BCA17) {
        return dll_list_ptr;
    }
    
    void* next_dll;
    __asm__ __volatile__ (
        "movq (%1), %0"
        : "=r" (next_dll)
        : "r" (dll_list_ptr)
    );

    return find_kernel32(next_dll);
}

uint64_t find_func_indx(void* names_table, void* dllbase, uint32_t* hashes, uint64_t* counters, uint64_t amount) {
    uint64_t ctr = 0;
    uint64_t added = 0;
    uint8_t* curr_name;

    while(added < amount) {
        // ExitProcess - 0x73E2D87E
        // LoadLibraryA - 0xEC0E4E8E
        // GetProcAddress - 0x7C0DFCAA
        // GetConsoleWindow - 0x6AF5E778

        __asm__ __volatile__ (
            "movl (%1, %2, 4), %%eax\n" // eax = RVA
            "addq %3, %%rax\n"          // rax = RVA + dllbase
            "movq %%rax, %0"            // curr_name = rax
            : "=r" (curr_name)          // %0
            : "r" (names_table),        // %1
              "r" (ctr),                // %2
              "r" (dllbase)             // %3
            : "rax", "memory"
        );

        uint32_t hashed = ror13_ascii(curr_name);

        for(size_t i=0; i < amount; i++) {
            if(hashes[i] == hashed) {
                counters[i] = ctr;
                added++;
            }
        }
        
        ctr++;
    }

    return ctr;
}

void find_func_pointer(void** functions, uint64_t* indexes, uint64_t amount, void* ordinals_table, void* functions_table, void* dllbase) {
    for(unsigned int i=0; i < amount; i++) {
        uint64_t curr_indx = indexes[i];
        void* curr_func;

        __asm__ __volatile__ (
            "movzwl  (%1, %4, 2), %%eax\n"  // ax = correct ordinal
            "movl (%2, %%rax, 4), %%edi\n" // edi = RVA of the correct function
            "addq %3, %%rdi\n"
            "movq %%rdi, %0"
            : "=r" (curr_func)          // %0
            : "r" (ordinals_table),     // %1
              "r" (functions_table),    // %2
              "r" (dllbase),            // %3
              "r" (curr_indx)           // %4
            : "rax", "rdi", "memory"
        );

        functions[i] = curr_func;
    }
}


void load_functions(PEB_Scavenger* scavenger) {
    void* names_table_offset;
    void* ordinals_table_offset;
    void* functions_table_offset;

    __asm__ __volatile__ (
        "movl 0x20(%1), %%eax\n"
        "addq %2, %%rax\n"
        "movq %%rax, %0"
        : "=r" (names_table_offset)
        : "r" (scavenger->ExportTable), "r" (scavenger->DLLBase)
        : "memory", "%rax"
    );

    __asm__ __volatile__ (
        "movl 0x24(%1), %%eax\n"
        "addq %2, %%rax\n"
        "movq %%rax, %0"
        : "=r" (ordinals_table_offset)
        : "r" (scavenger->ExportTable), "r" (scavenger->DLLBase)
        : "memory", "%rax"
    );

    __asm__ __volatile__ (
        "movl 0x1c(%1), %%eax\n"
        "addq %2, %%rax\n"
        "movq %%rax, %0"
        : "=r" (functions_table_offset)
        : "r" (scavenger->ExportTable), "r" (scavenger->DLLBase)
        : "memory", "%rax"
    );

    // ExitProcess, LoadLibraryA, GetProcAddress
    uint32_t hashes[4] = {0x73E2D87E,0xEC0E4E8E,0x7C0DFCAA,0x6AF5E778};
    uint64_t counters[4];

    find_func_indx(names_table_offset, scavenger->DLLBase, hashes, counters, 4);

    void* functions[4];

    find_func_pointer(functions, counters, 4, ordinals_table_offset, functions_table_offset, scavenger->DLLBase);

    scavenger->ExitProcess = functions[0];
    scavenger->LoadLibraryA = functions[1];
    scavenger->GetProcAddress = functions[2];
    // functions[3] = GetConsoleWindow
    __asm__ __volatile__ (
        "sub $40, %%rsp\n"      // 32 (shadow) + 8 (alinhamento)
        "call *%1\n"            // Chama GetConsoleWindow (retorno em RAX)
        "add $40, %%rsp\n"      // Restaura a pilha
        : "=a" (scavenger->ConsoleHandle) // "=a" força o compilador a ler de RAX
        : "r" (functions[3])    // Endereço da função
        : "rcx", "rdx", "r8", "r9", "r10", "r11", "memory" 
    );
}

void* getDllAddr(unsigned char name[32], PEB_Scavenger* s) {
    void* addr;

    __asm__ __volatile__ (
        "pushq %%rbp\n"             // Saves rbp
        "movq %%rsp, %%rbp\n"       // Creates stack frame
        "andq $-16, %%rsp\n"        // Aligns stack pointer
        "subq $32, %%rsp\n"         // Shadows space
        "movq %2, %%rcx\n"          // Loads the name of the dll into rcx
        "call *%1\n"                // Calls LoadLibraryA
        "movq %%rbp, %%rsp\n"       // Restores RSP
        "popq %%rbp\n"              // Restores RBP
        "movq %%rax, %0\n"          // Moves the address of the dll in rax to addr
        : "=r" (addr)
        : "r" (s->LoadLibraryA), "r" (name)
        : "rax", "rcx", "rdx", "r8", "r9", "r10", "r11", "memory"
    );

    return addr;
}

void* getDllFunctionAddr(unsigned char name[32], void* dll_addr, PEB_Scavenger* s) {
    void* addr;

    __asm__ __volatile__ (
        "pushq %%rbp\n"             // Saves rbp
        "movq %%rsp, %%rbp\n"       // Creates stack frame
        "andq $-16, %%rsp\n"        // Aligns stack pointer
        "subq $32, %%rsp\n"         // Shadows space
        "movq %3, %%rcx\n"          // Loads the name of the function inside the dll into rdx
        "movq %2, %%rdx\n"          // Stores the address of the function side rcx
        "call *%1\n"                // Calls GetProcAddress
        "movq %%rbp, %%rsp\n"       // Restores RSP
        "popq %%rbp\n"              // Restores RBP
        "movq %%rax, %0\n"          // Moves the address of the dll in rax to addr
        : "=r" (addr)
        : "r" (s->GetProcAddress), "r" (name), "r" (dll_addr)
        : "rax", "rcx", "rdx", "r8", "r9", "r10", "r11", "memory"
    );

    return addr;
}

void quit(PEB_Scavenger* s) {
    uint64_t ret_val;
    __asm__ __volatile__ (
        "sub $32, %%rsp\n"
        "xor %%rcx, %%rcx\n"
        "call *%1\n"
        "add $32, %%rsp\n"
        "movq %%rax, %0"
        : "=r" (ret_val)
        : "r" (s->ExitProcess)
        : "rcx", "rdx", "r8", "r9", "rax", "memory"
    );
}

PEB_Scavenger init_scavenger() {
    PEB_Scavenger s;

    __asm__ __volatile__ (
        "movq %%gs:0x60, %0\n" // %0 = PEB VA
        "movq 0x18(%0), %0\n" // %0 = LDR VA
        "movq 0x10(%0), %0" // %0 = InLoadOrderModuleList VA
        : "+r" (s.DLLBase)
        :
        : "memory"
    );

    s.DLLBase = find_kernel32(s.DLLBase);

    __asm__ __volatile__ (
        "movq 0x30(%2), %%rbx\n"    // rbx = DllBase (Offset 0x30 da LDR_ENTRY)
        "movl 0x3c(%%rbx), %%eax\n" // eax = e_lfanew
        "addq %%rbx, %%rax\n"       // rax = NT_HEADER VA
        
        "movl 0x88(%%rax), %%edi\n" // edi = Export Table RVA
        "addq %%rbx, %%rdi\n"       // rdi = Export Table VA (Absolute)

        "movq %%rbx, %0\n"          // s.DLLBase = rbx
        "movq %%rdi, %1\n"          // s.ExportTable = rdi
        : "=r" (s.DLLBase),         // %0
          "=r" (s.ExportTable)      // %1
        : "r" (s.DLLBase)           // %2 (Entrada da lista vinda do find_kernel32)
        : "rax", "rbx", "rdi", "memory"
    );

    load_functions(&s);

    return s;
}