/* Siv3D private configuration for the statically linked Expat parser. */
#ifndef EXPAT_CONFIG_H
#define EXPAT_CONFIG_H 1

#if defined(_WIN32) || (defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__)
#  define BYTEORDER 1234
#elif defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
#  define BYTEORDER 4321
#else
#  error Unknown byte order for Expat
#endif

/* Windows selects rand_s through _WIN32 in xmlparse.c. */
#if defined(__APPLE__)
#  define HAVE_ARC4RANDOM_BUF 1
#elif defined(__linux__)
#  define HAVE_GETRANDOM 1
#endif

/* XML_DTD stays undefined. Siv3D rejects DOCTYPE in the start handler. */
#define XML_CONTEXT_BYTES 1024
#define XML_GE 1
#define XML_NS 1

#endif
