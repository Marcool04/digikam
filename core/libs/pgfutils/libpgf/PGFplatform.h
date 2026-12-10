/*
 * The Progressive Graphics File; http://www.libpgf.org
 *
 * $Date: 2007-06-12 19:27:47 +0200 (Di, 12 Jun 2007) $
 * $Revision: 307 $
 *
 * This file Copyright (C) 2006 xeraina GmbH, Switzerland
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU LESSER GENERAL PUBLIC LICENSE
 * as published by the Free Software Foundation; either version 2.1
 * of the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA  02111-1307, USA.
 */

//////////////////////////////////////////////////////////////////////
/// @file PGFplatform.h
/// @brief PGF platform specific definitions
/// @author C. Stamm

#pragma once

#include <cassert>
#include <cmath>
#include <cstdlib>
#include <cstdint>

//-------------------------------------------------------------------------------
// Endianess detection taken from lcms2 header.
// This list can be endless, so only some checks are performed over here.
//-------------------------------------------------------------------------------
#if defined(_HOST_BIG_ENDIAN) || defined(__BIG_ENDIAN__) || defined(WORDS_BIGENDIAN)
#define PGF_USE_BIG_ENDIAN 1
#endif

#if defined(__sgi__) || defined(__sgi) || defined(__powerpc__) || defined(__sparc) || defined(__sparc__)
#define PGF_USE_BIG_ENDIAN 1
#endif

#if defined(__ppc__) || defined(__s390__) || defined(__s390x__)
#define PGF_USE_BIG_ENDIAN 1
#endif

#ifdef TARGET_CPU_PPC
#define PGF_USE_BIG_ENDIAN 1
#endif

//-------------------------------------------------------------------------------
// ROI support
//-------------------------------------------------------------------------------
#ifndef NPGFROI
#define __PGFROISUPPORT__ // without ROI support the program code gets simpler and smaller
#endif

//-------------------------------------------------------------------------------
// 32 bit per channel support
//-------------------------------------------------------------------------------
#ifndef NPGF32
#define __PGF32SUPPORT__ // without 32 bit the memory consumption during encoding and decoding is much lesser
#endif

//-------------------------------------------------------------------------------
//  32 Bit platform constants
//-------------------------------------------------------------------------------
constexpr uint32_t WordWidth = 32;                  ///< WordBytes*8
constexpr uint32_t WordWidthLog = 5;                ///< ld of WordWidth
constexpr uint32_t WordMask = 0xFFFFFFE0;           ///< least WordWidthLog bits are zero
constexpr uint32_t WordBytes = 4;                   ///< sizeof(uint32_t)
constexpr uint32_t WordBytesMask = 0xFFFFFFFC;      ///< least WordBytesLog bits are zero
constexpr uint32_t WordBytesLog = 2;                ///< ld of WordBytes

//-------------------------------------------------------------------------------
// Alignment macros (used in PGF based libraries)
//-------------------------------------------------------------------------------
//#define DWWIDTHBITS(bits) (((bits) + WordWidth - 1) & WordMask)       ///< aligns scanline width in bits to DWORD value
//#define DWWIDTH(bytes)        (((bytes) + WordBytes - 1) & WordBytesMask) ///< aligns scanline width in bytes to DWORD value
//#define DWWIDTHREST(bytes)    ((WordBytes - (bytes)%WordBytes)%WordBytes) ///< DWWIDTH(bytes) - bytes

///< aligns scanline width in bits to DWORD value
constexpr uint32_t DWWIDTHBITS(uint32_t bits) {
    return (bits + WordWidth - 1) & WordMask;
}

///< aligns scanline width in bytes to DWORD value
constexpr uint32_t DWWIDTH(uint32_t bytes) {
    return (bytes + WordBytes - 1) & WordBytesMask;
}

///< DWWIDTH(bytes) - bytes
constexpr uint32_t DWWIDTHREST(uint32_t bytes) {
    return (WordBytes - bytes%WordBytes)%WordBytes;
}

//-------------------------------------------------------------------------------
// Min-Max macros
//-------------------------------------------------------------------------------
#ifndef __min
    #define __min(x, y)     ((x) <= (y) ? (x) : (y))
    #define __max(x, y)     ((x) >= (y) ? (x) : (y))
#endif // __min

//-------------------------------------------------------------------------------
//  Defines -- Adobe image modes.
//-------------------------------------------------------------------------------
constexpr uint8_t ImageModeBitmap = 0;
constexpr uint8_t ImageModeGrayScale = 1;
constexpr uint8_t ImageModeIndexedColor = 2;
constexpr uint8_t ImageModeRGBColor = 3;
constexpr uint8_t ImageModeCMYKColor = 4;
constexpr uint8_t ImageModeHSLColor = 5;
constexpr uint8_t ImageModeHSBColor = 6;
constexpr uint8_t ImageModeMultichannel = 7;
constexpr uint8_t ImageModeDuotone = 8;
constexpr uint8_t ImageModeLabColor = 9;
constexpr uint8_t ImageModeGray16 = 10; // 565
constexpr uint8_t ImageModeRGB48 = 11;
constexpr uint8_t ImageModeLab48 = 12;
constexpr uint8_t ImageModeCMYK64 = 13;
constexpr uint8_t ImageModeDeepMultichannel = 14;
constexpr uint8_t ImageModeDuotone16 = 15;
// pgf extension
constexpr uint8_t ImageModeRGBA = 17;
constexpr uint8_t ImageModeGray32 = 18; // MSB is 0 (can be interpreted as signed 15.16 fixed point format)
constexpr uint8_t ImageModeRGB12 = 19;
constexpr uint8_t ImageModeRGB16 = 20;
constexpr uint8_t ImageModeUnknown = 255;

//-------------------------------------------------------------------------------
// WINDOWS
//-------------------------------------------------------------------------------
#if defined(WIN32) || defined(WINCE) || defined(WIN64)
#define VC_EXTRALEAN        // Exclude rarely-used stuff from Windows headers

//-------------------------------------------------------------------------------
// MFC
//-------------------------------------------------------------------------------
#ifdef _MFC_VER
#ifndef _WIN32_WINNT            // Specifies that the minimum required platform is Windows Vista.
#define _WIN32_WINNT 0x0600     // Change this to the appropriate value to target other versions of Windows.
#endif
#include <afx.h>
#include <afxwin.h>         // MFC core and standard components
#include <afxext.h>         // MFC extensions
#include <afxdtctl.h>       // MFC support for Internet Explorer 4 Common Controls
#ifndef _AFX_NO_AFXCMN_SUPPORT
#include <afxcmn.h>         // MFC support for Windows Common Controls
#endif // _AFX_NO_AFXCMN_SUPPORT

#else

#include <windows.h>
#include <ole2.h>

#endif // _MFC_VER
//-------------------------------------------------------------------------------

#define DllExport   __declspec( dllexport )

//-------------------------------------------------------------------------------
// unsigned number type definitions
//-------------------------------------------------------------------------------
using DWORD = unsigned long;
using ULONG = unsigned long;

//-------------------------------------------------------------------------------
// signed number type definitions
//-------------------------------------------------------------------------------
using BOOL = signed int;
using LONG = signed long;

//-------------------------------------------------------------------------------
// other types
//-------------------------------------------------------------------------------
typedef int OSError;
typedef bool (__cdecl *CallbackPtr)(double percent, bool escapeAllowed, void *data);

//-------------------------------------------------------------------------------
// struct type definitions
//-------------------------------------------------------------------------------

//-------------------------------------------------------------------------------
// DEBUG macros
//-------------------------------------------------------------------------------
#ifndef ASSERT
    #ifdef _DEBUG
        #define ASSERT(x)   assert(x)
    #else
        #if defined(__GNUC__)
            #define ASSERT(ignore)((void) 0)
        #elif _MSC_VER >= 1300
            #define ASSERT      __noop
        #else
            #define ASSERT ((void)0)
        #endif
    #endif //_DEBUG
#endif //ASSERT

//-------------------------------------------------------------------------------
// Exception handling macros
//-------------------------------------------------------------------------------
#ifdef NEXCEPTIONS
    extern OSError _PGF_Error_;
    extern OSError GetLastPGFError();

    #define ReturnWithError(err) { _PGF_Error_ = err; return; }
    #define ReturnWithError2(err, ret) { _PGF_Error_ = err; return ret; }
#else
    #define ReturnWithError(err) throw pgf::IOException(err)
    #define ReturnWithError2(err, ret) throw pgf::IOException(err)
#endif //NEXCEPTIONS

//-------------------------------------------------------------------------------
// constants
//-------------------------------------------------------------------------------
constexpr short FSFromStart = FILE_BEGIN;       // 0
constexpr short FSFromCurrent = FILE_CURRENT;   // 1
constexpr short FSFromEnd = FILE_END;           // 2

//#define INVALID_SET_FILE_POINTER  (DWORD)-1

//-------------------------------------------------------------------------------
// IO Error constants
//-------------------------------------------------------------------------------
constexpr OSError NoError = ERROR_SUCCESS;          ///< no error
constexpr OSError AppError = 0x20000000;            ///< all application error messages must be larger than this value
constexpr OSError InsufficientMemory = 0x20000001;  ///< memory allocation was not successfull
constexpr OSError InvalidStreamPos = 0x20000002;    ///< invalid memory stream position
constexpr OSError EscapePressed = 0x20000003;       ///< user break by ESC
constexpr OSError WrongVersion = 0x20000004;        ///< wrong PGF version
constexpr OSError FormatCannotRead = 0x20000005;    ///< wrong data file format
constexpr OSError ImageTooSmall = 0x20000006;       ///< image is too small
constexpr OSError ZlibError = 0x20000007;           ///< error in zlib functions
constexpr OSError ColorTableError = 0x20000008;     ///< errors related to color table size
constexpr OSError PNGError = 0x20000009;            ///< errors in png functions
constexpr OSError MissingData = 0x2000000A;         ///< expected data cannot be read

//-------------------------------------------------------------------------------
// methods
//-------------------------------------------------------------------------------
inline OSError FileRead(HANDLE hFile, int *count, void *buffPtr) {
    if (ReadFile(hFile, buffPtr, *count, (ULONG *)count, nullptr)) {
        return NoError;
    } else {
        return GetLastError();
    }
}

inline OSError FileWrite(HANDLE hFile, int *count, void *buffPtr) {
    if (WriteFile(hFile, buffPtr, *count, (ULONG *)count, nullptr)) {
        return NoError;
    } else {
        return GetLastError();
    }
}

inline OSError GetFPos(HANDLE hFile, uint64_t *pos) {
#ifdef WINCE
    LARGE_INTEGER li;
    li.QuadPart = 0;

    li.LowPart = SetFilePointer (hFile, li.LowPart, &li.HighPart, FILE_CURRENT);
    if (li.LowPart == INVALID_SET_FILE_POINTER) {
        OSError err = GetLastError();
        if (err != NoError) {
            return err;
        }
    }
    *pos = li.QuadPart;
    return NoError;
#else
    LARGE_INTEGER li;
    li.QuadPart = 0;
    if (SetFilePointerEx(hFile, li, (PLARGE_INTEGER)pos, FILE_CURRENT)) {
        return NoError;
    } else {
        return GetLastError();
    }
#endif
}

inline OSError SetFPos(HANDLE hFile, int posMode, int64_t posOff) {
#ifdef WINCE
    LARGE_INTEGER li;
    li.QuadPart = posOff;

    if (SetFilePointer (hFile, li.LowPart, &li.HighPart, posMode) == INVALID_SET_FILE_POINTER) {
        OSError err = GetLastError();
        if (err != NoError) {
            return err;
        }
    }
    return NoError;
#else
    LARGE_INTEGER li;
    li.QuadPart = posOff;
    if (SetFilePointerEx(hFile, li, nullptr, posMode)) {
        return NoError;
    } else {
        return GetLastError();
    }
#endif
}
#endif //WIN32


//-------------------------------------------------------------------------------
// Apple OSX
//-------------------------------------------------------------------------------
#ifdef __APPLE__
#define __POSIX__
#endif // __APPLE__


//-------------------------------------------------------------------------------
// LINUX
//-------------------------------------------------------------------------------
#if defined(__linux__) || defined(__GLIBC__)
#define __POSIX__
#endif // __linux__ or __GLIBC__


//-------------------------------------------------------------------------------
// SOLARIS
//-------------------------------------------------------------------------------
#ifdef __sun
#define __POSIX__
#endif // __sun


//-------------------------------------------------------------------------------
// *BSD
//-------------------------------------------------------------------------------
#if defined(__NetBSD__) || defined(__OpenBSD__) || defined(__FreeBSD__)
#ifndef __POSIX__
#define __POSIX__
#endif

#ifndef off64_t
#define off64_t off_t
#endif

#ifndef lseek64
#define lseek64 lseek
#endif

#endif // __NetBSD__ or __OpenBSD__ or __FreeBSD__


//-------------------------------------------------------------------------------
// POSIX *NIXes
//-------------------------------------------------------------------------------

#ifdef __POSIX__
#include <unistd.h>
#include <errno.h>
#include <stdint.h>     // for int64_t and uint64_t
#include <string.h>     // memcpy()

#undef major

//-------------------------------------------------------------------------------
// unsigned number type definitions
//-------------------------------------------------------------------------------
using DWORD = unsigned long;
using ULONG = unsigned long;

//-------------------------------------------------------------------------------
// signed number type definitions
//-------------------------------------------------------------------------------
using BOOL = signed int;
using LONG = signed long;

//-------------------------------------------------------------------------------
// other types
//-------------------------------------------------------------------------------
typedef int                 OSError;
typedef int                 HANDLE;
typedef unsigned long       ULONG_PTR;
typedef void*               PVOID;
typedef char*               LPTSTR;
typedef bool (*CallbackPtr)(double percent, bool escapeAllowed, void *data);

//-------------------------------------------------------------------------------
// struct type definitions
//-------------------------------------------------------------------------------
typedef struct tagRGBTRIPLE {
    uint8_t rgbtBlue;
    uint8_t rgbtGreen;
    uint8_t rgbtRed;
} RGBTRIPLE;

typedef struct tagRGBQUAD {
    uint8_t rgbBlue;
    uint8_t rgbGreen;
    uint8_t rgbRed;
    uint8_t rgbReserved;
} RGBQUAD;

typedef union _LARGE_INTEGER {
  struct {
    DWORD LowPart;
    LONG HighPart;
  } u;
  int64_t QuadPart;
} LARGE_INTEGER, *PLARGE_INTEGER;
#endif // __POSIX__


#if defined(__POSIX__) || defined(WINCE)
// CMYK macros
#define GetKValue(cmyk)      ((uint8_t)(cmyk))
#define GetYValue(cmyk)      ((uint8_t)((cmyk)>> 8))
#define GetMValue(cmyk)      ((uint8_t)((cmyk)>>16))
#define GetCValue(cmyk)      ((uint8_t)((cmyk)>>24))
#define CMYK(c,m,y,k)        ((COLORREF)((((uint8_t)(k)|((uint16_t)((uint8_t)(y))<<8))|(((DWORD)(uint8_t)(m))<<16))|(((DWORD)(uint8_t)(c))<<24)))

//-------------------------------------------------------------------------------
// methods
//-------------------------------------------------------------------------------
/* The MulDiv function multiplies two 32-bit values and then divides the 64-bit
 * result by a third 32-bit value. The return value is rounded up or down to
 * the nearest integer.
 * http://msdn.microsoft.com/library/default.asp?url=/library/en-us/winprog/winprog/muldiv.asp
 * */
__inline int MulDiv(int nNumber, int nNumerator, int nDenominator) {
    int64_t multRes = nNumber*nNumerator;
    int32_t divRes = int32_t(multRes/nDenominator);
    return divRes;
}
#endif // __POSIX__ or WINCE


#ifdef __POSIX__
//-------------------------------------------------------------------------------
// DEBUG macros
//-------------------------------------------------------------------------------
#ifndef ASSERT
    #ifdef _DEBUG
        #define ASSERT(x)   assert(x)
    #else
        #define ASSERT(x)
    #endif //_DEBUG
#endif //ASSERT

//-------------------------------------------------------------------------------
// Exception handling macros
//-------------------------------------------------------------------------------
#ifdef NEXCEPTIONS
    extern OSError _PGF_Error_;
    extern OSError GetLastPGFError();

    #define ReturnWithError(err) { _PGF_Error_ = err; return; }
    #define ReturnWithError2(err, ret) { _PGF_Error_ = err; return ret; }
#else
    #define ReturnWithError(err) throw IOException(err)
    #define ReturnWithError2(err, ret) throw IOException(err)
#endif //NEXCEPTIONS

#define THROW_ throw(IOException)
#define CONST const

//-------------------------------------------------------------------------------
// constants
//-------------------------------------------------------------------------------
constexpr short FSFromStart = SEEK_SET;
constexpr short FSFromCurrent = SEEK_CUR;
constexpr short FSFromEnd = SEEK_END;
#if defined(__cplusplus) && __cplusplus < 201103L
    #define nullptr         NULL
#endif

//-------------------------------------------------------------------------------
// IO Error constants
//-------------------------------------------------------------------------------
constexpr OSError NoError = 0x0000;         ///< no error
constexpr OSError AppError = 0x2000;            ///< all application error messages must be larger than this value
constexpr OSError InsufficientMemory = 0x2001;  ///< memory allocation was not successfull
constexpr OSError InvalidStreamPos = 0x2002;    ///< invalid memory stream position
constexpr OSError EscapePressed = 0x2003;       ///< user break by ESC
constexpr OSError WrongVersion = 0x2004;        ///< wrong PGF version
constexpr OSError FormatCannotRead = 0x2005;    ///< wrong data file format
constexpr OSError ImageTooSmall = 0x2006;       ///< image is too small
constexpr OSError ZlibError = 0x2007;           ///< error in zlib functions
constexpr OSError ColorTableError = 0x2008;     ///< errors related to color table size
constexpr OSError PNGError = 0x2009;            ///< errors in png functions
constexpr OSError MissingData = 0x200A;         ///< expected data cannot be read

//-------------------------------------------------------------------------------
// methods
//-------------------------------------------------------------------------------
__inline OSError FileRead(HANDLE hFile, int *count, void *buffPtr) {
    *count = (int)read(hFile, buffPtr, *count);
    if (*count != -1) {
        return NoError;
    } else {
        return errno;
    }
}

__inline OSError FileWrite(HANDLE hFile, int *count, void *buffPtr) {
    *count = (int)write(hFile, buffPtr, (size_t)*count);
    if (*count != -1) {
        return NoError;
    } else {
        return errno;
    }
}

__inline OSError GetFPos(HANDLE hFile, uint64_t *pos) {
    #ifdef __APPLE__
        off_t ret;
        if ((ret = lseek(hFile, 0, SEEK_CUR)) == -1) {
            return errno;
        } else {
            *pos = (uint64_t)ret;
            return NoError;
        }
    #else
        off64_t ret;
        if ((ret = lseek64(hFile, 0, SEEK_CUR)) == -1) {
            return errno;
        } else {
            *pos = (uint64_t)ret;
            return NoError;
        }
    #endif
}

__inline OSError SetFPos(HANDLE hFile, int posMode, int64_t posOff) {
    #ifdef __APPLE__
        if ((lseek(hFile, (off_t)posOff, posMode)) == -1) {
            return errno;
        } else {
            return NoError;
        }
    #else
        if ((lseek64(hFile, (off64_t)posOff, posMode)) == -1) {
            return errno;
        } else {
            return NoError;
        }
    #endif
}

#endif /* __POSIX__ */
//-------------------------------------------------------------------------------


//-------------------------------------------------------------------------------
//  Big Endian
//-------------------------------------------------------------------------------
#ifdef PGF_USE_BIG_ENDIAN

#ifndef _lrotl
    #define _lrotl(x,n) (((x) << ((uint32_t)(n))) | ((x) >> (32 - (uint32_t)(n))))
#endif

__inline uint16_t ByteSwap(uint16_t wX) {
    return ((wX & 0xFF00) >> 8) | ((wX & 0x00FF) << 8);
}

__inline uint32_t ByteSwap(uint32_t dwX) {
#ifdef _X86_
    _asm mov eax, dwX
    _asm bswap eax
    _asm mov dwX, eax
    return dwX;
#else
    return _lrotl(((dwX & 0xFF00FF00) >> 8) | ((dwX & 0x00FF00FF) << 8), 16);
#endif
}

#if defined(WIN32) || defined(WIN64)
__inline uint64_t ByteSwap(uint64_t ui64) {
    return _byteswap_uint64(ui64);
}
#endif

#define __VAL(x) ByteSwap(x)

#else //PGF_USE_BIG_ENDIAN

    #define __VAL(x) (x)

#endif //PGF_USE_BIG_ENDIAN

// OpenMP rules (inspired from libraw project)
// NOTE: Use LIBPGF_DISABLE_OPENMP to disable OpenMP support in whole libpgf
#ifndef LIBPGF_DISABLE_OPENMP
# if defined (_OPENMP)
#  if defined (WIN32) || defined(WIN64)
#   if defined (_MSC_VER) && (_MSC_VER >= 1500)
//   VS2008 SP1 and VS2010+ : OpenMP works OK
#    define LIBPGF_USE_OPENMP
#   elif defined (__INTEL_COMPILER) && (__INTEL_COMPILER >=910)
//   untested on 9.x and 10.x, Intel documentation claims OpenMP 2.5 support in 9.1
#    define LIBPGF_USE_OPENMP
#   else
#    undef LIBPGF_USE_OPENMP
#   endif
//  Not Win32
#  elif (defined(__APPLE__) || defined(__MACOSX__)) && defined(_REENTRANT)
#   undef LIBPGF_USE_OPENMP
#  else
#   define LIBPGF_USE_OPENMP
#  endif
# endif // defined (_OPENMP)
#endif // ifndef LIBPGF_DISABLE_OPENMP
#ifdef LIBPGF_USE_OPENMP
#include <omp.h>
#endif

