/*
 * The Progressive Graphics File; http://www.libpgf.org
 *
 * $Date: 2007-06-11 10:56:17 +0200 (Mo, 11 Jun 2007) $
 * $Revision: 299 $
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
/// @file PGFtypes.h
/// @brief PGF definitions
/// @author C. Stamm

#pragma once

#include "PGFplatform.h"

//-------------------------------------------------------------------------------
//  Codec versions
//
// Version 2:   modified data structure PGFHeader (backward compatibility assured)
// Version 4:   DataT: int32_t instead of int16_t, allows 30 bit per pixel and channel (backward compatibility assured)
// Version 5:   ROI, new block-reordering scheme (backward compatibility assured)
// Version 6:   modified data structure PGFPreHeader: hSize (header size) is now a uint32_t instead of a uint16_t (backward compatibility assured)
// Version 7:   last two bytes in header are now used for extended version numbers; new data representation for bitmaps (backward compatibility assured)
//
//-------------------------------------------------------------------------------
#define PGFMajorNumber      7
#define PGFYear             26      // leading zeros are possible
#define PGFWeek             45      // leading zeros are possible

#define PPCAT_NX(A, B) A ## B
#define PPCAT(A, B) PPCAT_NX(A, B)
#define STRINGIZE_NX(A) #A
#define STRINGIZE(A) STRINGIZE_NX(A)

//#define PGFCodecVersionID     0x072645
#define PGFCodecVersionID PPCAT(PPCAT(PPCAT(0x0, PGFMajorNumber), PGFYear), PGFWeek)
//#define PGFCodecVersion       "7.26.45"       ///< Major number, Minor number: Year (2) Week (2)
#define PGFCodecVersion STRINGIZE(PPCAT(PPCAT(PPCAT(PPCAT(PGFMajorNumber, .), PGFYear), .), PGFWeek))

namespace pgf {
    //-------------------------------------------------------------------------------
    //  Image constants
    //-------------------------------------------------------------------------------
    constexpr const char* PGFMagic = "PGF";     ///< PGF identification
    constexpr int MaxLevel = 30;                ///< maximum number of transform levels
    constexpr int NSubbands = 4;                ///< number of subbands per level
    constexpr int MaxChannels = 8;              ///< maximum number of (color) channels
    constexpr int DownsampleThreshold = 3;      ///< if quality is larger than this threshold than downsampling is used
    constexpr int ColorTableLen = 256;          ///< size of color lookup table (clut)
    // version flags
    constexpr int Version2 = 2;                 ///< data structure PGFHeader of major version 2
    constexpr int PGF32 = 4;                    ///< 32 bit values are used -> allows at maximum 30 input bits, otherwise 16 bit values are used -> allows at maximum 14 input bits
    constexpr int PGFROI = 8;                   ///< supports Regions Of Interest
    constexpr int Version5 = 16;                ///< new coding scheme since major version 5
    constexpr int Version6 = 32;                ///< hSize in PGFPreHeader uses 32 bits instead of 16 bits
    constexpr int Version7 = 64;                ///< Codec major and minor version number stored in PGFHeader
    // version numbers
    #ifdef __PGF32SUPPORT__
    constexpr int PGFVersion = (Version2 | PGF32 | Version5 | Version6 | Version7); ///< current standard version
    #else
    constexpr int PGFVersion = (Version2 |         Version5 | Version6 | Version7); ///< current standard version
    #endif

    //-------------------------------------------------------------------------------
    //  Coder constants
    //-------------------------------------------------------------------------------
    constexpr uint32_t BufferSize = 16384;                  ///< must be a multiple of WordWidth, BufferSize <= UINT16_MAX
    constexpr uint32_t BufferLen = BufferSize/WordWidth;    ///< number of words per buffer
    constexpr uint32_t CodeBufferLen = BufferSize;          ///< number of words in code buffer (CodeBufferLen > BufferLen)
    constexpr int RLblockSizeLen = 15;          ///< block size length (< 16): ld(BufferSize) < RLblockSizeLen <= 2*ld(BufferSize)
    constexpr int LinBlockSize = 8;             ///< side length of a coefficient block in a HH or LL subband
    constexpr int InterBlockSize = 4;           ///< side length of a coefficient block in a HL or LH subband
    #ifdef __PGF32SUPPORT__
    constexpr int MaxBitPlanes = 31;            ///< maximum number of bit planes of m_value: 32 minus sign bit
    #else
    constexpr int MaxBitPlanes = 15;            ///< maximum number of bit planes of m_value: 16 minus sign bit
    #endif
    constexpr int MaxBitPlanesLog = 5;          ///< number of bits to code the maximum number of bit planes (in 32 or 16 bit mode)
    constexpr int MaxQuality = MaxBitPlanes;    ///< maximum quality

    //-------------------------------------------------------------------------------
    // Types
    //-------------------------------------------------------------------------------
    namespace Orient {
        using Orientation = uint8_t;

        constexpr Orientation LL = 0;
        constexpr Orientation HL = 1;
        constexpr Orientation LH = 2;
        constexpr Orientation HH = 3;
    }
    namespace UP {
        using Policy = uint32_t;

        constexpr Policy Skip = 0, CachePrefix = 1, CacheAll = 2;
    }
    enum class ProgressMode { Relative, Absolute };

    /// general PGF file structure
    /// PGFPreHeader PGFHeader [PGFPostHeader] LevelLengths Level_n-1 Level_n-2 ... Level_0
    /// PGFPostHeader ::= [ColorTable] [UserData]
    /// LevelLengths  ::= uint32_t[nLevels]

#pragma pack(1)
/////////////////////////////////////////////////////////////////////
/// PGF magic and version (part of PGF pre-header)
/// @author C. Stamm
/// @brief PGF identification and version
    struct PGFMagicVersion {
        char magic[3]{};            ///< PGF identification = "PGF"
        uint8_t version{};          ///< PGF version
    };
    static_assert(sizeof(PGFMagicVersion) == 4, "wrong number of bytes");

    /////////////////////////////////////////////////////////////////////
    /// PGF pre-header defined header length and PGF identification and version
    /// @author C. Stamm
    /// @brief PGF pre-header
    struct PGFPreHeader : PGFMagicVersion {
        uint32_t hSize{};               ///< total size of PGFHeader, [ColorTable], and [UserData] in bytes (since Version 6: 4 Bytes)
    };
    static_assert(sizeof(PGFPreHeader) == 8, "wrong number of bytes");

    /////////////////////////////////////////////////////////////////////
    /// Version number since major version 7
    /// @author C. Stamm
    /// @brief version number stored in header since major version 7
    struct PGFVersionNumber {
#ifdef PGF_USE_BIG_ENDIAN
        uint16_t week : 6;  ///< week number in a year
        uint16_t year : 6;  ///< year since 2000 (year 2001 = 1)
        uint16_t major : 4; ///< major version number
#else
        uint16_t major : 4; ///< major version number
        uint16_t year : 6;  ///< year since 2000 (year 2001 = 1)
        uint16_t week : 6;  ///< week number in a year
#endif // PGF_USE_BIG_ENDIAN

        PGFVersionNumber(uint8_t _major, uint8_t _year, uint8_t _week)
            : major(_major)
            , year(_year)
            , week(_week)
        {
        }
    };
    static_assert(sizeof(PGFVersionNumber) == 2, "wrong number of bytes");

    /////////////////////////////////////////////////////////////////////
    /// PGF header contains image information
    /// @author C. Stamm
    /// @brief PGF header
    struct PGFHeader {
        uint32_t width;             ///< image width in pixels
        uint32_t height;                ///< image height in pixels
        uint8_t nLevels;                ///< number of FWT transforms
        uint8_t quality;                ///< quantization parameter: 0=lossless, 4=standard, 6=poor quality
        uint8_t bpp;                    ///< bits per pixel
        uint8_t channels;               ///< number of channels
        uint8_t mode;                   ///< image mode according to Adobe's image modes
        uint8_t usedBitsPerChannel; ///< number of used bits per channel in 16- and 32-bit per channel modes
        PGFVersionNumber version;   ///< codec version number: (since Version 7)

        PGFHeader()
            : width(0)
            , height(0)
            , nLevels(0)
            , quality(0)
            , bpp(0)
            , channels(0)
            , mode(ImageModeUnknown)
            , usedBitsPerChannel(0)
            , version(0, 0, 0)
        {
        }
    };
    static_assert(sizeof(PGFHeader) == 16, "wrong number of bytes");

    /////////////////////////////////////////////////////////////////////
    /// PGF post-header is optional. It contains color table and user data
    /// @author C. Stamm
    /// @brief Optional PGF post-header
    struct PGFPostHeader {
        RGBQUAD clut[ColorTableLen]{};  ///< color table for indexed color images (optional part of file header)
        uint8_t* userData{};                ///< user data of size userDataLen (optional part of file header)
        uint32_t userDataLen{};         ///< user data size in bytes (not part of file header)
        uint32_t cachedUserDataLen{};       ///< cached user data size in bytes (not part of file header)
    };
    static_assert(sizeof(PGFPostHeader) == 1040, "wrong number of bytes");

    /////////////////////////////////////////////////////////////////////
    /// ROI block header is used with ROI coding scheme. It contains block size and tile end flag
    /// @author C. Stamm
    /// @brief Block header used with ROI coding scheme
    union ROIBlockHeader {
        uint16_t val;                       ///< unstructured union value
        /// @brief Named ROI block header (part of the union)
        struct RBH {
#ifdef PGF_USE_BIG_ENDIAN
            uint16_t tileEnd : 1;   ///< 1: last part of a tile
            uint16_t bufferSize : RLblockSizeLen;   ///< number of uncoded uint32_t values in a block
#else
            uint16_t bufferSize : RLblockSizeLen;   ///< number of uncoded uint32_t values in a block
            uint16_t tileEnd : 1;   ///< 1: last part of a tile
#endif // PGF_USE_BIG_ENDIAN
        } rbh;  ///< ROI block header
        // total: 2 Bytes

        /// Constructor
        /// @param v Buffer size
        ROIBlockHeader(uint16_t v) { val = v; }

        /// Constructor
        /// @param size Buffer size
        /// @param end 0/1 Flag; 1: last part of a tile
        ROIBlockHeader(uint32_t size, bool end) { ASSERT(size < (1 << RLblockSizeLen)); rbh.bufferSize = size; rbh.tileEnd = end; }
    };
    static_assert(sizeof(ROIBlockHeader::RBH) == 2, "wrong number of bytes");
    static_assert(sizeof(ROIBlockHeader) == 2, "wrong number of bytes");

#pragma pack()

    /////////////////////////////////////////////////////////////////////
    /// PGF I/O exception
    /// @author C. Stamm
    /// @brief PGF exception
    struct IOException {
        OSError error;              ///< operating system error code

        /// Standard constructor
        IOException() : error(NoError) {}

        /// Constructor
        /// @param err Run-time error
        IOException(OSError err) : error(err) {}
    };

    /////////////////////////////////////////////////////////////////////
    /// Rectangle
    /// @author C. Stamm
    /// @brief Rectangle
    struct PGFRect {
        uint32_t left, top, right, bottom;

        /// Standard constructor
        PGFRect()
            : left(0)
            , top(0)
            , right(0)
            , bottom(0)
        {}

        /// Constructor
        /// @param x Left offset
        /// @param y Top offset
        /// @param width Rectangle width
        /// @param height Rectangle height
        PGFRect(uint32_t x, uint32_t y, uint32_t width, uint32_t height)
            : left(x)
            , top(y)
            , right(x + width)
            , bottom(y + height)
        {}

#ifdef WIN32
        PGFRect(const RECT& rect)
            : left(rect.left)
            , top(rect.top)
            , right(rect.right)
            , bottom(rect.bottom)
        {
            ASSERT(rect.left >= 0 && rect.right >= 0 && rect.left <= rect.right);
            ASSERT(rect.top >= 0 && rect.bottom >= 0 && rect.top <= rect.bottom);
        }

        PGFRect& operator=(const RECT& rect) {
            left = rect.left; top = rect.top; right = rect.right; bottom = rect.bottom;
            return *this;
        }

        operator RECT() {
            RECT rect = { (LONG)left, (LONG)top, (LONG)right, (LONG)bottom };
            return rect;
        }
#endif

        /// @return Rectangle width
        uint32_t Width() const { return right - left; }

        /// @return Rectangle height
        uint32_t Height() const { return bottom - top; }

        /// Test if point (x,y) is inside this rectangle (inclusive top-left edges, exclusive bottom-right edges)
        /// @param x Point coordinate x
        /// @param y Point coordinate y
        /// @return True if point (x,y) is inside this rectangle (inclusive top-left edges, exclusive bottom-right edges)
        bool IsInside(uint32_t x, uint32_t y) const { return (x >= left && x < right && y >= top && y < bottom); }

        /**
        *Moves a rect.
        *@param rect The rectangle.
        *@param shiftH Horizontal shift.
        *@param shiftV Vertical shift.
         */
        void Offset(int32_t shiftH, int32_t shiftV) {
            left += shiftH;
            top += shiftV;
            right += shiftH;
            bottom += shiftV;
        }

        /**
        *Calculates the intersection of two rectangles.
        *@param rect1 A source rectangle.
        *@param rect2 Another source rectangle.
        *@param resultRect The intersection rectangle.
        *@return A boolean, indicating whether the intersection was successful (shared region).
         */
        friend bool Intersect(const PGFRect& rect1, const PGFRect& rect2, PGFRect& resultRect) {
            if ((rect1.right > rect2.left) && (rect2.right > rect1.left) &&
                (rect1.bottom > rect2.top) && (rect2.bottom > rect1.top)) {

                resultRect.left = __max(rect1.left, rect2.left);
                resultRect.top = __max(rect1.top, rect2.top);
                resultRect.right = __min(rect1.right, rect2.right);
                resultRect.bottom = __min(rect1.bottom, rect2.bottom);
                return true;
            } else { // no intersection
                resultRect.left = resultRect.top = resultRect.right = resultRect.bottom = 0;
                return false;
            }
        }

        /**
        *Returns true if both rectangles are equal.
        *@param rect1 A source rectangle.
        *@param rect2 Another source rectangle.
        *@return A boolean, indicating whether the two rectangles are equal.
         */
        bool operator==(const PGFRect& rect2) const {
            return (bottom == rect2.bottom && left == rect2.left && right == rect2.right && top == rect2.top);
        }

        bool operator!=(const PGFRect& rect2) const {
            return !(*this == rect2);
        }

    };

#ifdef __PGF32SUPPORT__
    typedef int32_t DataT;
#else
    typedef int16_t DataT;
#endif

    typedef void (*RefreshCB)(void* p);

    //-------------------------------------------------------------------------------
    // Image constants
    //-------------------------------------------------------------------------------
    constexpr size_t MagicVersionSize = sizeof(pgf::PGFMagicVersion);
    constexpr size_t PreHeaderSize = sizeof(pgf::PGFPreHeader);
    constexpr size_t HeaderSize = sizeof(pgf::PGFHeader);
    constexpr size_t ColorTableSize = (ColorTableLen*sizeof(RGBQUAD));
    constexpr size_t DataTSize = sizeof(pgf::DataT);
    constexpr size_t MaxUserDataSize = 0x7FFFFFFF;
}
