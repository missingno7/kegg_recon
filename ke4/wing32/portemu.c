/* portemu.c - emulate the few privileged instructions Krypton Egg's Win32 build executes.
 *
 * Windows 95 let Win32 programs run CLI/STI and IN/OUT (the VGA retrace port 3DAh) through its virtual machine
 * manager; NT-based Windows raises STATUS_PRIVILEGED_INSTRUCTION instead. A vectored exception handler installed
 * when WING32.DLL loads decodes the faulting instruction, emulates it and resumes after it.
 * Every port the game touches is logged once to wing32.log next to the game.
 */
#include <windows.h>
#include <stdio.h>

static LARGE_INTEGER qpc_freq;
static FILE *log_file;
static unsigned char seen_in[0x10000 / 8], seen_out[0x10000 / 8];
static LONG faults;

static void log_port(const char *dir, unsigned port, unsigned value, unsigned size, DWORD eip, unsigned char *seen)
{
    if (seen[port >> 3] & (1u << (port & 7)))
        return;
    seen[port >> 3] |= (unsigned char)(1u << (port & 7));
    if (log_file) {
        fprintf(log_file, "%s port %#06x size %u value %#x at eip %#010lx\n", dir, port, size, value,
                (unsigned long)eip);
        fflush(log_file);
    }
}

/* VGA input status 1 (3DAh): bit 3 = vertical retrace (~70 Hz, active ~4% of the frame), bit 0 = display
 * disabled (toggles per scanline). Derived from the performance counter so polling loops see real time. */
static unsigned vga_status(void)
{
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    double t = (double)now.QuadPart / (double)qpc_freq.QuadPart;
    double frame = t * 70.086;
    double phase = frame - (double)(long long)frame;
    unsigned value = 0;
    if (phase >= 0.96)
        value |= 0x08 | 0x01;
    double line = t * 31469.0;
    if (line - (double)(long long)line >= 0.8)
        value |= 0x01;
    return value;
}

static unsigned port_read(unsigned port, unsigned size, DWORD eip)
{
    unsigned value = 0xffffffffu;
    if (port == 0x3da || port == 0x3ba)
        value = vga_status();
    log_port("in ", port, value, size, eip, seen_in);
    return value;
}

static void port_write(unsigned port, unsigned value, unsigned size, DWORD eip)
{
    log_port("out", port, value, size, eip, seen_out);
}

static void set_acc(CONTEXT *c, unsigned size, unsigned value)
{
    if (size == 1)
        c->Eax = (c->Eax & ~0xffu) | (value & 0xff);
    else if (size == 2)
        c->Eax = (c->Eax & ~0xffffu) | (value & 0xffff);
    else
        c->Eax = value;
}

static LONG CALLBACK on_exception(EXCEPTION_POINTERS *ep)
{
    DWORD code = ep->ExceptionRecord->ExceptionCode;
    if (code != STATUS_PRIVILEGED_INSTRUCTION)
        return EXCEPTION_CONTINUE_SEARCH;
    CONTEXT *c = ep->ContextRecord;
    unsigned char *ip = (unsigned char *)c->Eip;
    unsigned len = 0, size = 1;
    int opsize16 = 0;
    {
        if (ip[0] == 0x66) {
            opsize16 = 1;
            len = 1;
        }
        unsigned char op = ip[len];
        unsigned wide = opsize16 ? 2 : 4;
        switch (op) {
        case 0xfa: /* cli */
        case 0xfb: /* sti */
            len += 1;
            break;
        case 0xe4: /* in al,imm8 */
        case 0xe5: /* in eax,imm8 */
            size = op == 0xe4 ? 1 : wide;
            set_acc(c, size, port_read(ip[len + 1], size, c->Eip));
            len += 2;
            break;
        case 0xec: /* in al,dx */
        case 0xed: /* in eax,dx */
            size = op == 0xec ? 1 : wide;
            set_acc(c, size, port_read(c->Edx & 0xffff, size, c->Eip));
            len += 1;
            break;
        case 0xe6: /* out imm8,al */
        case 0xe7:
            size = op == 0xe6 ? 1 : wide;
            port_write(ip[len + 1], c->Eax, size, c->Eip);
            len += 2;
            break;
        case 0xee: /* out dx,al */
        case 0xef:
            size = op == 0xee ? 1 : wide;
            port_write(c->Edx & 0xffff, c->Eax, size, c->Eip);
            len += 1;
            break;
        default:
            if (log_file) {
                fprintf(log_file, "UNHANDLED exception %#lx at eip %#010lx: %02x %02x %02x %02x\n",
                        (unsigned long)code, (unsigned long)c->Eip, ip[0], ip[1], ip[2], ip[3]);
                fflush(log_file);
            }
            return EXCEPTION_CONTINUE_SEARCH;
        }
    }
    InterlockedIncrement(&faults);
    c->Eip += len;
    return EXCEPTION_CONTINUE_EXECUTION;
}

BOOL WINAPI DllMain(HINSTANCE inst, DWORD reason, LPVOID reserved)
{
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        char path[MAX_PATH];
        DWORD n = GetModuleFileNameA(NULL, path, MAX_PATH);
        while (n && path[n - 1] != '\\')
            n--;
        lstrcpyA(path + n, "wing32.log");
        log_file = fopen(path, "w");
        QueryPerformanceFrequency(&qpc_freq);
        AddVectoredExceptionHandler(1, on_exception);
        DisableThreadLibraryCalls(inst);
    } else if (reason == DLL_PROCESS_DETACH && log_file) {
        fprintf(log_file, "emulated privileged instructions: %ld\n", faults);
        fclose(log_file);
    }
    return TRUE;
}
