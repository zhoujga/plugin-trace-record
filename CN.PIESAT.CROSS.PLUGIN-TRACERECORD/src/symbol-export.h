#if defined _WIN32 || defined __CYGWIN__
    #ifdef __GNUC__
        #define SYMBOL_EXPORT __attribute__ ((dllexport))
    #else
        #define SYMBOL_EXPORT __declspec(dllexport)
    #endif
#else
    #define SYMBOL_EXPORT __attribute__ ((visibility ("default")))
#endif
