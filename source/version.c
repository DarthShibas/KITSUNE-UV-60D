// Changed for KITSUNE on the KSUN UV60D, 2026. The changes are listed in KITSUNE.md

#ifdef VERSION_STRING
    #define VER     " "VERSION_STRING
#else
    #define VER     ""
#endif

    const char Version[]      = AUTHOR_STRING_2 " " VERSION_STRING_2;
    const char Edition[]      = EDITION_STRING;

const char UART_Version[] = "KITSUNE " VERSION_STRING_2 "\r\n";
