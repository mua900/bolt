#ifndef BOLT_BUILD_HPP
#define BOLT_BUILD_HPP

    #if defined(BOLT_DLL_EXPORT)
        #ifdef _MSC_VER
            #if defined(BOLT_LIBRARY_BUILD)
                #define BOLT_EXPORT __declspec(dllexport)
            #else
                #define BOLT_EXPORT __declspec(dllimport)
            #endif
        #elif defined(_WIN32) || defined(__CYGWIN__)
            #if defined(BOLT_LIBRARY_BUILD)
                #define BOLT_EXPORT __attribute__((dllexport))
            #else
                #define BOLT_EXPORT __attribute__((dllimport))
            #endif
        #else
            #define BOLT_EXPORT __attribute__((visibility("default")))
        #endif
    #else
        // static library
        #define BOLT_EXPORT
    #endif

#endif // BOLT_BUILD_HPP
