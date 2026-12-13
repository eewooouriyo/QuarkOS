
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;
typedef signed int i32;

#define VGA_MEMORY ((volatile u16*)0xB8000)
#define VGA_WIDTH 80
#define VGA_HEIGHT 25
#define HISTORY_SIZE 8
#define COMMAND_SIZE 128

#define COLOR_BLACK 0
#define COLOR_BLUE 1
#define COLOR_GREEN 2
#define COLOR_CYAN 3
#define COLOR_RED 4
#define COLOR_MAGENTA 5
#define COLOR_BROWN 6
#define COLOR_LIGHT_GRAY 7
#define COLOR_DARK_GRAY 8
#define COLOR_LIGHT_BLUE 9
#define COLOR_LIGHT_GREEN 10
#define COLOR_LIGHT_CYAN 11
#define COLOR_LIGHT_RED 12
#define COLOR_LIGHT_MAGENTA 13
#define COLOR_YELLOW 14
#define COLOR_WHITE 15

static u8 current_color = 0x07;
static char prompt[24] = "quark";
static char history[HISTORY_SIZE][COMMAND_SIZE];
static u32 history_count = 0;
static u32 history_next = 0;

static void console_set_color(u8 foreground, u8 background);
static void console_clear(void);
static void console_putc(char c);
static void console_write(const char* text);
static void console_write_line(const char* text);
static void console_write_number(u32 number);
static void console_write_hex(u32 number);
static void console_write_binary(u32 number);
static void system_banner(void);
static void shell_run(void);
static void shell_execute(char* command);
static void keyboard_read_line(char* buffer, u32 max_length);
static char keyboard_read_char(void);
static int string_equal(const char* a, const char* b);
static int string_starts_with(const char* text, const char* prefix);
static void console_scroll(void);
static u16 get_cursor(void);
static void set_cursor(u16 position);
static u8 inb(u16 port);
static void outb(u16 port, u8 value);
static void cpu_halt(void);
static void cpu_reboot(void);
static void cpu_info(void);
static void show_history(void);
static void calculate(const char* expression);
static u32 parse_number(const char* text, int* valid);
static void qpkg_command(const char* args);
static void ssh_command(const char* args);
static void network_command(void);
static void remember_command(const char* command);
static void trim(char* text);
static int starts_with_argument(const char* text, const char* prefix);

/* ============================================================
   KERNEL ENTRY
   ============================================================ */

__attribute__((section(".text"), used, noinline))
void kernel_main(void)
{
    console_set_color(COLOR_LIGHT_GRAY, COLOR_BLACK);
    console_clear();

    system_banner();

    console_set_color(COLOR_LIGHT_GREEN, COLOR_BLACK);
    console_write_line("[OK] VGA console initialized");
    console_write_line("[OK] Protected mode initialized");
    console_write_line("[OK] PS/2 keyboard polling");
    console_write_line("[OK] QuarkOS shell initialized");

    console_set_color(COLOR_YELLOW, COLOR_BLACK);
    console_write_line("[INFO] Network stack: not implemented");
    console_write_line("[INFO] Package installation: not implemented");
    console_write_line("[INFO] SSH: not implemented");

    console_set_color(COLOR_LIGHT_GRAY, COLOR_BLACK);
    console_write_line("");
    console_write_line("Welcome to QuarkOS 0.0.2.");
    console_write_line("Type 'help' to see available commands.");
    console_write_line("");

    shell_run();
    cpu_halt();
}

/* ============================================================
   HARDWARE I/O
   ============================================================ */

static u8 inb(u16 port)
{
    u8 result;
    __asm__ volatile("inb %1, %0" : "=a"(result) : "Nd"(port));
    return result;
}

static void outb(u16 port, u8 value)
{
    __asm__ volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}

static void cpu_halt(void)
{
    __asm__ volatile("cli");

    for (;;)
        __asm__ volatile("hlt");
}

static void cpu_reboot(void)
{
    console_write_line("Rebooting QuarkOS...");

    __asm__ volatile("cli");

    while (inb(0x64) & 2)
        ;

    outb(0x64, 0xFE);

    for (;;)
        __asm__ volatile("hlt");
}

/* ============================================================
   VGA CURSOR
   ============================================================ */

static u16 get_cursor(void)
{
    u16 position;

    outb(0x3D4, 14);
    position = (u16)inb(0x3D5) << 8;

    outb(0x3D4, 15);
    position |= inb(0x3D5);

    if (position >= VGA_WIDTH * VGA_HEIGHT)
        position = VGA_WIDTH * (VGA_HEIGHT - 1);

    return position;
}

static void set_cursor(u16 position)
{
    if (position >= VGA_WIDTH * VGA_HEIGHT)
        position = VGA_WIDTH * (VGA_HEIGHT - 1);

    outb(0x3D4, 14);
    outb(0x3D5, (u8)(position >> 8));

    outb(0x3D4, 15);
    outb(0x3D5, (u8)position);
}

/* ============================================================
   CONSOLE
   ============================================================ */

static void console_set_color(u8 foreground, u8 background)
{
    current_color = (u8)((background << 4) | (foreground & 15));
}

static void console_clear(void)
{
    u32 i;
    u16 blank = (u16)(' ' | ((u16)current_color << 8));

    for (i = 0; i < VGA_WIDTH * VGA_HEIGHT; i++)
        VGA_MEMORY[i] = blank;

    set_cursor(0);
}

static void console_scroll(void)
{
    u32 i;
    u16 blank = (u16)(' ' | ((u16)current_color << 8));

    for (i = 0; i < VGA_WIDTH * (VGA_HEIGHT - 1); i++)
        VGA_MEMORY[i] = VGA_MEMORY[i + VGA_WIDTH];

    for (i = VGA_WIDTH * (VGA_HEIGHT - 1);
         i < VGA_WIDTH * VGA_HEIGHT; i++)
        VGA_MEMORY[i] = blank;

    set_cursor(VGA_WIDTH * (VGA_HEIGHT - 1));
}

static void console_putc(char c)
{
    u16 position = get_cursor();
    u16 row = position / VGA_WIDTH;
    u16 column = position % VGA_WIDTH;

    if (c == '\n')
        position = (u16)((row + 1) * VGA_WIDTH);
    else if (c == '\r')
        position = (u16)(row * VGA_WIDTH);
    else if (c == '\b')
    {
        if (position > 0)
        {
            position--;
            VGA_MEMORY[position] =
                (u16)(' ' | ((u16)current_color << 8));
        }
    }
    else if (c == '\t')
    {
        u32 spaces = 4 - (column % 4);

        while (spaces--)
            console_putc(' ');

        return;
    }
    else
    {
        VGA_MEMORY[position] =
            (u16)((u8)c | ((u16)current_color << 8));
        position++;
    }

    if (position >= VGA_WIDTH * VGA_HEIGHT)
    {
        console_scroll();
        return;
    }

    set_cursor(position);
}

static void console_write(const char* text)
{
    while (*text)
        console_putc(*text++);
}

static void console_write_line(const char* text)
{
    console_write(text);
    console_putc('\n');
}

static void console_write_number(u32 number)
{
    char buffer[11];
    u32 i = 0;

    if (!number)
    {
        console_putc('0');
        return;
    }

    while (number && i < sizeof(buffer))
    {
        buffer[i++] = (char)('0' + number % 10);
        number /= 10;
    }

    while (i)
        console_putc(buffer[--i]);
}

static void console_write_hex(u32 number)
{
    static const char digits[] = "0123456789ABCDEF";
    int shift;

    console_write("0x");

    for (shift = 28; shift >= 0; shift -= 4)
        console_putc(digits[(number >> shift) & 15]);
}

static void console_write_binary(u32 number)
{
    int bit;
    int started = 0;

    console_write("0b");

    for (bit = 31; bit >= 0; bit--)
    {
        u8 value = (u8)((number >> bit) & 1);

        if (value || started || bit == 0)
        {
            console_putc(value ? '1' : '0');
            started = 1;
        }
    }
}

/* ============================================================
   STRING UTILITIES
   ============================================================ */

static int string_equal(const char* a, const char* b)
{
    while (*a && *b)
    {
        if (*a != *b)
            return 0;

        a++;
        b++;
    }

    return *a == '\0' && *b == '\0';
}

static int string_starts_with(const char* text, const char* prefix)
{
    while (*prefix)
    {
        if (*text != *prefix)
            return 0;

        text++;
        prefix++;
    }

    return 1;
}

static int starts_with_argument(const char* text, const char* prefix)
{
    u32 i = 0;

    while (prefix[i])
    {
        if (text[i] != prefix[i])
            return 0;
        i++;
    }

    return text[i] == ' ' || text[i] == '\0';
}

static void trim(char* text)
{
    u32 length = 0;

    while (text[length])
        length++;

    while (length && (text[length - 1] == ' ' ||
                      text[length - 1] == '\t'))
        text[--length] = '\0';
}

/* ============================================================
   CPU INFORMATION
   ============================================================ */

static void cpu_info(void)
{
    u32 eax = 0;
    u32 ebx, ecx, edx;
    char vendor[13];
    u32 i;

    __asm__ volatile(
        "cpuid"
        : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx)
        : "a"(0)
    );

    vendor[0] = (char)(ebx);
    vendor[1] = (char)(ebx >> 8);
    vendor[2] = (char)(ebx >> 16);
    vendor[3] = (char)(ebx >> 24);

    vendor[4] = (char)(edx);
    vendor[5] = (char)(edx >> 8);
    vendor[6] = (char)(edx >> 16);
    vendor[7] = (char)(edx >> 24);

    vendor[8] = (char)(ecx);
    vendor[9] = (char)(ecx >> 8);
    vendor[10] = (char)(ecx >> 16);
    vendor[11] = (char)(ecx >> 24);
    vendor[12] = '\0';

    console_write("CPU vendor: ");
    console_write_line(vendor);

    __asm__ volatile(
        "cpuid"
        : "=a"(eax), "=b"(ebx), "=c"(ecx), "=d"(edx)
        : "a"(1), "c"(0)
    );

    console_write("CPU signature: ");
    console_write_hex(eax);
    console_putc('\n');

    console_write("Feature flags EDX: ");
    console_write_hex(edx);
    console_putc('\n');

    i = 0;
    (void)i;
}

/* ============================================================
   SYSTEM BANNER
   ============================================================ */

static void system_banner(void)
{
    console_set_color(COLOR_LIGHT_CYAN, COLOR_BLACK);

    console_write_line("================================================");
    console_write_line("                    QuarkOS");
    console_write_line("           Experimental Hobby OS");
    console_write_line("================================================");

    console_set_color(COLOR_LIGHT_GRAY, COLOR_BLACK);

    console_write_line("Architecture : x86 32-bit");
    console_write_line("Boot mode    : BIOS");
    console_write_line("Display      : VGA text mode");
    console_write_line("Version      : 0.0.2");
    console_write_line("================================================");
    console_write_line("");
}

/* ============================================================
   PS/2 KEYBOARD
   ============================================================ */

static char keyboard_read_char(void)
{
    static const char normal_map[128] = {
        0, 27,
        '1','2','3','4','5','6','7','8','9','0',
        '-','=','\b','\t',
        'q','w','e','r','t','y','u','i','o','p',
        '[',']','\n',0,
        'a','s','d','f','g','h','j','k','l',
        ';','\'','`',0,'\\',
        'z','x','c','v','b','n','m',',','.','/',
        0,'*',0,' ',
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        '-'
    };

    static const char shifted_map[128] = {
        0, 27,
        '!','@','#','$','%','^','&','*','(',')',
        '_','+','\b','\t',
        'Q','W','E','R','T','Y','U','I','O','P',
        '{','}','\n',0,
        'A','S','D','F','G','H','J','K','L',
        ':','"','~',0,'|',
        'Z','X','C','V','B','N','M','<','>','?',
        0,'*',0,' ',
        0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,
        '-'
    };

    static u8 shift = 0;

    for (;;)
    {
        u8 scan;

        if (!(inb(0x64) & 1))
            continue;

        scan = inb(0x60);

        if (scan == 0x2A || scan == 0x36)
        {
            shift = 1;
            continue;
        }

        if (scan == 0xAA || scan == 0xB6)
        {
            shift = 0;
            continue;
        }

        if (scan & 0x80)
            continue;

        if (scan >= 128)
            continue;

        return shift ? shifted_map[scan] : normal_map[scan];
    }
}

static void keyboard_read_line(char* buffer, u32 max_length)
{
    u32 length = 0;

    if (!max_length)
        return;

    for (;;)
    {
        char c = keyboard_read_char();

        if (c == '\n')
        {
            console_putc('\n');
            break;
        }

        if (c == '\b')
        {
            if (length)
            {
                length--;
                console_putc('\b');
            }
            continue;
        }

        if (c >= 32 && c <= 126 && length < max_length - 1)
        {
            buffer[length++] = c;
            console_putc(c);
        }
    }

    buffer[length] = '\0';
}

/* ============================================================
   COMMAND HISTORY
   ============================================================ */

static void remember_command(const char* command)
{
    u32 i = 0;

    if (!command[0])
        return;

    while (command[i] && i < COMMAND_SIZE - 1)
    {
        history[history_next][i] = command[i];
        i++;
    }

    history[history_next][i] = '\0';

    history_next = (history_next + 1) % HISTORY_SIZE;

    if (history_count < HISTORY_SIZE)
        history_count++;
}

static void show_history(void)
{
    u32 i;
    u32 start = (history_next + HISTORY_SIZE - history_count) % HISTORY_SIZE;

    console_write_line("Command history:");

    for (i = 0; i < history_count; i++)
    {
        u32 index = (start + i) % HISTORY_SIZE;

        console_write("  ");
        console_write_number(i + 1);
        console_write(". ");
        console_write_line(history[index]);
    }
}

/* ============================================================
   NUMBER PARSING AND CALCULATOR
   ============================================================ */

static u32 parse_number(const char* text, int* valid)
{
    u32 value = 0;
    u32 base = 10;
    u32 i = 0;

    *valid = 0;

    if (text[0] == '0' && (text[1] == 'x' || text[1] == 'X'))
    {
        base = 16;
        i = 2;
    }

    if (!text[i])
        return 0;

    for (; text[i]; i++)
    {
        u32 digit;
        char c = text[i];

        if (c >= '0' && c <= '9')
            digit = (u32)(c - '0');
        else if (c >= 'a' && c <= 'f')
            digit = (u32)(c - 'a' + 10);
        else if (c >= 'A' && c <= 'F')
            digit = (u32)(c - 'A' + 10);
        else
            return 0;

        if (digit >= base)
            return 0;

        value = value * base + digit;
    }

    *valid = 1;
    return value;
}

static void calculate(const char* expression)
{
    char left[24];
    char right[24];
    u32 i = 0;
    u32 j = 0;
    u32 a, b;
    int valid_a, valid_b;
    char operation = 0;

    while (expression[i] == ' ')
        i++;

    while (expression[i] && expression[i] != ' ' &&
           expression[i] != '+' && expression[i] != '-' &&
           expression[i] != '*' && expression[i] != '/')
    {
        if (j >= sizeof(left) - 1)
            break;

        left[j++] = expression[i++];
    }

    left[j] = '\0';

    while (expression[i] == ' ')
        i++;

    operation = expression[i++];

    while (expression[i] == ' ')
        i++;

    j = 0;

    while (expression[i] && expression[i] != ' ')
    {
        if (j >= sizeof(right) - 1)
            break;

        right[j++] = expression[i++];
    }

    right[j] = '\0';

    a = parse_number(left, &valid_a);
    b = parse_number(right, &valid_b);

    if (!valid_a || !valid_b ||
        (operation != '+' && operation != '-' &&
         operation != '*' && operation != '/'))
    {
        console_write_line("Usage: calc 5 + 8");
        return;
    }

    console_write("Result: ");

    switch (operation)
    {
        case '+':
            console_write_number(a + b);
            break;

        case '-':
            if (a >= b)
                console_write_number(a - b);
            else
            {
                console_putc('-');
                console_write_number(b - a);
            }
            break;

        case '*':
            console_write_number(a * b);
            break;

        case '/':
            if (!b)
            {
                console_write_line("Division by zero.");
                return;
            }
            console_write_number(a / b);
            break;
    }

    console_putc('\n');
}

/* ============================================================
   QPKG PACKAGE MANAGER FOUNDATION
   ============================================================ */

static void qpkg_command(const char* args)
{
    if (string_equal(args, "") || string_equal(args, "help"))
    {
        console_write_line("QPKG - QuarkOS Package Manager");
        console_write_line("Commands:");
        console_write_line("  qpkg list");
        console_write_line("  qpkg search NAME");
        console_write_line("  qpkg info NAME");
        console_write_line("  qpkg install NAME");
        console_write_line("  qpkg remove NAME");
        console_write_line("  qpkg update");
        console_write_line("  qpkg upgrade");
        console_write_line("");
        console_write_line("Package catalog:");
        console_write_line("  calculator");
        console_write_line("  sysinfo");
        console_write_line("  textutils");
        console_write_line("  hexutils");
        console_write_line("  benchmark");
        return;
    }

    if (string_equal(args, "list"))
    {
        console_write_line("Available package catalog:");
        console_write_line("  calculator - Basic calculator");
        console_write_line("  sysinfo    - System information");
        console_write_line("  textutils  - Text utilities");
        console_write_line("  hexutils   - Number conversions");
        console_write_line("  benchmark  - Performance tests");
        console_write_line("");
        console_write_line("These are catalog entries, not installed programs.");
        return;
    }

    if (string_starts_with(args, "search "))
    {
        console_write_line("Local catalog search is not implemented yet.");
        console_write_line("No package repository is configured.");
        return;
    }

    if (string_starts_with(args, "info "))
    {
        console_write_line("Package metadata is not available yet.");
        console_write_line("QPKG package format is pending.");
        return;
    }

    if (string_starts_with(args, "install ") ||
        string_starts_with(args, "remove ") ||
        string_equal(args, "update") ||
        string_equal(args, "upgrade"))
    {
        console_write_line("QPKG: package operations are not available yet.");
        console_write_line("Required components:");
        console_write_line("  - Disk filesystem");
        console_write_line("  - QPKG package format");
        console_write_line("  - Executable loader");
        console_write_line("  - Package repository");
        return;
    }

    console_write_line("Unknown QPKG command. Use 'qpkg help'.");
}

/* ============================================================
   NETWORK AND SSH FOUNDATION
   ============================================================ */

static void network_command(void)
{
    console_write_line("QuarkOS Network Status");
    console_write_line("----------------------");
    console_write_line("PCI enumeration : pending");
    console_write_line("Ethernet driver : unavailable");
    console_write_line("ARP             : unavailable");
    console_write_line("IPv4            : unavailable");
    console_write_line("TCP             : unavailable");
    console_write_line("UDP             : unavailable");
    console_write_line("Network status : offline");
}

static void ssh_command(const char* args)
{
    if (string_equal(args, "") || string_equal(args, "status"))
    {
        console_write_line("QSSH / OpenSSH status");
        console_write_line("---------------------");
        console_write_line("SSH client : unavailable");
        console_write_line("SSH server : unavailable");
        console_write_line("Encryption : not initialized");
        console_write_line("Reason: network stack is not implemented.");
        return;
    }

    if (string_equal(args, "help"))
    {
        console_write_line("SSH commands planned:");
        console_write_line("  ssh user@host");
        console_write_line("  ssh-keygen");
        console_write_line("  sshd start");
        console_write_line("  sshd stop");
        console_write_line("  sshd status");
        return;
    }

    console_write_line("SSH is not available in this build.");
    console_write_line("The TCP/IP stack and cryptography are required first.");
}

/* ============================================================
   SHELL COMMANDS
   ============================================================ */

static void shell_execute(char* command)
{
    int valid;
    u32 number;

    trim(command);

    if (!command[0])
        return;

    if (string_equal(command, "help"))
    {
        console_set_color(COLOR_LIGHT_CYAN, COLOR_BLACK);
        console_write_line("QuarkOS 0.0.2 - Command Reference");
        console_set_color(COLOR_LIGHT_GRAY, COLOR_BLACK);

        console_write_line("SYSTEM:");
        console_write_line("  help       Show commands");
        console_write_line("  info       System information");
        console_write_line("  about      About QuarkOS");
        console_write_line("  version    Version");
        console_write_line("  cpu        CPU information");
        console_write_line("  clear      Clear screen");
        console_write_line("  reboot     Restart computer");
        console_write_line("  halt       Halt CPU");

        console_write_line("");
        console_write_line("UTILITIES:");
        console_write_line("  echo TEXT  Print text");
        console_write_line("  calc EXPR Calculate numbers");
        console_write_line("  hex N      Decimal/hex conversion");
        console_write_line("  dec N      Hex/decimal conversion");
        console_write_line("  bin N      Binary conversion");
        console_write_line("  history    Command history");

        console_write_line("");
        console_write_line("CONFIGURATION:");
        console_write_line("  color FG BG");
        console_write_line("  prompt NAME");

        console_write_line("");
        console_write_line("PACKAGES AND NETWORK:");
        console_write_line("  qpkg       Package manager");
        console_write_line("  sudo apt   APT compatibility alias");
        console_write_line("  network    Network status");
        console_write_line("  ssh        SSH status");
        console_write_line("  ssh help   SSH command reference");
        return;
    }

    if (string_equal(command, "info"))
    {
        console_write_line("System information:");
        console_write_line("OS: QuarkOS");
        console_write_line("Version: 0.0.2");
        console_write_line("Architecture: x86 32-bit");
        console_write_line("Mode: Protected mode");
        console_write_line("Display: VGA text mode");
        console_write_line("Keyboard: PS/2 polling");
        console_write_line("Interrupts: disabled");
        console_write_line("Filesystem: unavailable");
        console_write_line("Network: unavailable");
        return;
    }

    if (string_equal(command, "about"))
    {
        console_write_line("QuarkOS is an experimental hobby OS.");
        console_write_line("A small kernel and BIOS bootloader.");
        console_write_line("Written in C and NASM.");
        return;
    }

    if (string_equal(command, "version"))
    {
        console_write_line("QuarkOS 0.0.2");
        return;
    }

    if (string_equal(command, "cpu"))
    {
        cpu_info();
        return;
    }

    if (string_equal(command, "clear"))
    {
        console_clear();
        system_banner();
        return;
    }

    if (string_starts_with(command, "echo "))
    {
        console_write_line(command + 5);
        return;
    }

    if (string_equal(command, "echo"))
    {
        console_write_line("");
        return;
    }

    if (string_starts_with(command, "calc "))
    {
        calculate(command + 5);
        return;
    }

    if (starts_with_argument(command, "hex"))
    {
        number = parse_number(command + 3, &valid);

        if (!valid)
            console_write_line("Usage: hex 255");
        else
        {
            console_write_hex(number);
            console_putc('\n');
        }
        return;
    }

    if (starts_with_argument(command, "dec"))
    {
        number = parse_number(command + 3, &valid);

        if (!valid)
            console_write_line("Usage: dec 0xFF");
        else
        {
            console_write_number(number);
            console_putc('\n');
        }
        return;
    }

    if (starts_with_argument(command, "bin"))
    {
        number = parse_number(command + 3, &valid);

        if (!valid)
            console_write_line("Usage: bin 25");
        else
        {
            console_write_binary(number);
            console_putc('\n');
        }
        return;
    }

    if (string_equal(command, "history"))
    {
        show_history();
        return;
    }

    if (starts_with_argument(command, "color"))
    {
        u32 fg, bg;
        char a[8], b[8];
        u32 i = 0, j = 0;
        const char* p = command + 5;

        while (*p == ' ')
            p++;

        while (*p && *p != ' ' && i < sizeof(a) - 1)
            a[i++] = *p++;

        a[i] = '\0';

        while (*p == ' ')
            p++;

        while (*p && *p != ' ' && j < sizeof(b) - 1)
            b[j++] = *p++;

        b[j] = '\0';

        fg = parse_number(a, &valid);
        if (!valid || fg > 15)
        {
            console_write_line("Usage: color FG BG (0-15)");
            return;
        }

        bg = parse_number(b, &valid);
        if (!valid || bg > 15)
        {
            console_write_line("Usage: color FG BG (0-15)");
            return;
        }

        console_set_color((u8)fg, (u8)bg);
        console_write_line("Console colors changed.");
        return;
    }

    if (string_starts_with(command, "prompt "))
    {
        u32 i = 0;
        const char* p = command + 7;

        while (p[i] && i < sizeof(prompt) - 1)
        {
            prompt[i] = p[i];
            i++;
        }

        prompt[i] = '\0';
        console_write_line("Prompt changed.");
        return;
    }

    if (string_equal(command, "network") ||
        string_equal(command, "ip") ||
        string_equal(command, "ifconfig"))
    {
        network_command();
        return;
    }

    if (string_equal(command, "ssh"))
    {
        ssh_command("");
        return;
    }

    if (string_starts_with(command, "ssh "))
    {
        ssh_command(command + 4);
        return;
    }

    if (string_equal(command, "ssh-keygen") ||
        string_starts_with(command, "sshd"))
    {
        ssh_command("help");
        return;
    }

    if (string_equal(command, "qpkg"))
    {
        qpkg_command("");
        return;
    }

    if (string_starts_with(command, "qpkg "))
    {
        qpkg_command(command + 5);
        return;
    }

    if (string_starts_with(command, "sudo apt"))
    {
        const char* args = command + 8;

        while (*args == ' ')
            args++;

        console_write_line("QuarkOS APT compatibility mode:");
        console_write_line("APT commands are mapped to QPKG.");
        qpkg_command(args);
        return;
    }

    if (string_equal(command, "reboot"))
    {
        cpu_reboot();
        return;
    }

    if (string_equal(command, "halt"))
    {
        console_write_line("QuarkOS halted.");
        cpu_halt();
        return;
    }

    console_set_color(COLOR_LIGHT_RED, COLOR_BLACK);
    console_write("Unknown command: ");
    console_write_line(command);
    console_set_color(COLOR_LIGHT_GRAY, COLOR_BLACK);
    console_write_line("Type 'help' for available commands.");
}

/* ============================================================
   SHELL LOOP
   ============================================================ */

static void shell_run(void)
{
    char command[COMMAND_SIZE];

    for (;;)
    {
        console_set_color(COLOR_LIGHT_GREEN, COLOR_BLACK);
        console_write(prompt);

        console_set_color(COLOR_WHITE, COLOR_BLACK);
        console_write(" > ");

        console_set_color(COLOR_LIGHT_GRAY, COLOR_BLACK);

        keyboard_read_line(command, sizeof(command));
        remember_command(command);
        shell_execute(command);
    }
}
