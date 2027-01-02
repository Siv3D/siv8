//-----------------------------------------------
//
//	This file is part of the Siv3D Engine.
//
//	Copyright (c) 2008-2026 Ryo Suzuki
//	Copyright (c) 2016-2026 OpenSiv3D Project
//
//	Licensed under the MIT License.
//
//-----------------------------------------------

# pragma once
# include "Common.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	MIDIKey
	//
	////////////////////////////////////////////////////////////////

	/// @brief 音名に対応する MIDI ノート番号（0～127）です。
	/// @remark 中央のドは C4（60）、その上のラは A4（69）です。オクターブ −1 は CMinus1（0）のように表します。
	/// シャープは Sharp、フラットは Flat と書きます。例えば CSharp4 と DFlat4 はともに 61 です。
	/// `<termios.h>` などで B0 がマクロとして定義されている場合は、同じ音の CFlat1（23）を使えます。
	namespace MIDIKey
	{
		inline constexpr int32 CMinus1 = 0;
		inline constexpr int32 CSharpMinus1 = 1;
		inline constexpr int32 DFlatMinus1 = CSharpMinus1;
		inline constexpr int32 DMinus1 = 2;
		inline constexpr int32 DSharpMinus1 = 3;
		inline constexpr int32 EFlatMinus1 = DSharpMinus1;
		inline constexpr int32 EMinus1 = 4;
		inline constexpr int32 FFlatMinus1 = EMinus1;
		inline constexpr int32 FMinus1 = 5;
		inline constexpr int32 ESharpMinus1 = FMinus1;
		inline constexpr int32 FSharpMinus1 = 6;
		inline constexpr int32 GFlatMinus1 = FSharpMinus1;
		inline constexpr int32 GMinus1 = 7;
		inline constexpr int32 GSharpMinus1 = 8;
		inline constexpr int32 AFlatMinus1 = GSharpMinus1;
		inline constexpr int32 AMinus1 = 9;
		inline constexpr int32 ASharpMinus1 = 10;
		inline constexpr int32 BFlatMinus1 = ASharpMinus1;
		inline constexpr int32 BMinus1 = 11;
		inline constexpr int32 CFlat0 = BMinus1;

		inline constexpr int32 C0 = 12;
		inline constexpr int32 BSharpMinus1 = C0;
		inline constexpr int32 CSharp0 = 13;
		inline constexpr int32 DFlat0 = CSharp0;
		inline constexpr int32 D0 = 14;
		inline constexpr int32 DSharp0 = 15;
		inline constexpr int32 EFlat0 = DSharp0;
		inline constexpr int32 E0 = 16;
		inline constexpr int32 FFlat0 = E0;
		inline constexpr int32 F0 = 17;
		inline constexpr int32 ESharp0 = F0;
		inline constexpr int32 FSharp0 = 18;
		inline constexpr int32 GFlat0 = FSharp0;
		inline constexpr int32 G0 = 19;
		inline constexpr int32 GSharp0 = 20;
		inline constexpr int32 AFlat0 = GSharp0;
		inline constexpr int32 A0 = 21;
		inline constexpr int32 ASharp0 = 22;
		inline constexpr int32 BFlat0 = ASharp0;
		inline constexpr int32 CFlat1 = 23;
# ifndef B0
		inline constexpr int32 B0 = CFlat1;
# endif

		inline constexpr int32 C1 = 24;
		inline constexpr int32 BSharp0 = C1;
		inline constexpr int32 CSharp1 = 25;
		inline constexpr int32 DFlat1 = CSharp1;
		inline constexpr int32 D1 = 26;
		inline constexpr int32 DSharp1 = 27;
		inline constexpr int32 EFlat1 = DSharp1;
		inline constexpr int32 E1 = 28;
		inline constexpr int32 FFlat1 = E1;
		inline constexpr int32 F1 = 29;
		inline constexpr int32 ESharp1 = F1;
		inline constexpr int32 FSharp1 = 30;
		inline constexpr int32 GFlat1 = FSharp1;
		inline constexpr int32 G1 = 31;
		inline constexpr int32 GSharp1 = 32;
		inline constexpr int32 AFlat1 = GSharp1;
		inline constexpr int32 A1 = 33;
		inline constexpr int32 ASharp1 = 34;
		inline constexpr int32 BFlat1 = ASharp1;
		inline constexpr int32 B1 = 35;
		inline constexpr int32 CFlat2 = B1;

		inline constexpr int32 C2 = 36;
		inline constexpr int32 BSharp1 = C2;
		inline constexpr int32 CSharp2 = 37;
		inline constexpr int32 DFlat2 = CSharp2;
		inline constexpr int32 D2 = 38;
		inline constexpr int32 DSharp2 = 39;
		inline constexpr int32 EFlat2 = DSharp2;
		inline constexpr int32 E2 = 40;
		inline constexpr int32 FFlat2 = E2;
		inline constexpr int32 F2 = 41;
		inline constexpr int32 ESharp2 = F2;
		inline constexpr int32 FSharp2 = 42;
		inline constexpr int32 GFlat2 = FSharp2;
		inline constexpr int32 G2 = 43;
		inline constexpr int32 GSharp2 = 44;
		inline constexpr int32 AFlat2 = GSharp2;
		inline constexpr int32 A2 = 45;
		inline constexpr int32 ASharp2 = 46;
		inline constexpr int32 BFlat2 = ASharp2;
		inline constexpr int32 B2 = 47;
		inline constexpr int32 CFlat3 = B2;

		inline constexpr int32 C3 = 48;
		inline constexpr int32 BSharp2 = C3;
		inline constexpr int32 CSharp3 = 49;
		inline constexpr int32 DFlat3 = CSharp3;
		inline constexpr int32 D3 = 50;
		inline constexpr int32 DSharp3 = 51;
		inline constexpr int32 EFlat3 = DSharp3;
		inline constexpr int32 E3 = 52;
		inline constexpr int32 FFlat3 = E3;
		inline constexpr int32 F3 = 53;
		inline constexpr int32 ESharp3 = F3;
		inline constexpr int32 FSharp3 = 54;
		inline constexpr int32 GFlat3 = FSharp3;
		inline constexpr int32 G3 = 55;
		inline constexpr int32 GSharp3 = 56;
		inline constexpr int32 AFlat3 = GSharp3;
		inline constexpr int32 A3 = 57;
		inline constexpr int32 ASharp3 = 58;
		inline constexpr int32 BFlat3 = ASharp3;
		inline constexpr int32 B3 = 59;
		inline constexpr int32 CFlat4 = B3;

		inline constexpr int32 C4 = 60;
		inline constexpr int32 BSharp3 = C4;
		inline constexpr int32 CSharp4 = 61;
		inline constexpr int32 DFlat4 = CSharp4;
		inline constexpr int32 D4 = 62;
		inline constexpr int32 DSharp4 = 63;
		inline constexpr int32 EFlat4 = DSharp4;
		inline constexpr int32 E4 = 64;
		inline constexpr int32 FFlat4 = E4;
		inline constexpr int32 F4 = 65;
		inline constexpr int32 ESharp4 = F4;
		inline constexpr int32 FSharp4 = 66;
		inline constexpr int32 GFlat4 = FSharp4;
		inline constexpr int32 G4 = 67;
		inline constexpr int32 GSharp4 = 68;
		inline constexpr int32 AFlat4 = GSharp4;
		inline constexpr int32 A4 = 69;
		inline constexpr int32 ASharp4 = 70;
		inline constexpr int32 BFlat4 = ASharp4;
		inline constexpr int32 B4 = 71;
		inline constexpr int32 CFlat5 = B4;

		inline constexpr int32 C5 = 72;
		inline constexpr int32 BSharp4 = C5;
		inline constexpr int32 CSharp5 = 73;
		inline constexpr int32 DFlat5 = CSharp5;
		inline constexpr int32 D5 = 74;
		inline constexpr int32 DSharp5 = 75;
		inline constexpr int32 EFlat5 = DSharp5;
		inline constexpr int32 E5 = 76;
		inline constexpr int32 FFlat5 = E5;
		inline constexpr int32 F5 = 77;
		inline constexpr int32 ESharp5 = F5;
		inline constexpr int32 FSharp5 = 78;
		inline constexpr int32 GFlat5 = FSharp5;
		inline constexpr int32 G5 = 79;
		inline constexpr int32 GSharp5 = 80;
		inline constexpr int32 AFlat5 = GSharp5;
		inline constexpr int32 A5 = 81;
		inline constexpr int32 ASharp5 = 82;
		inline constexpr int32 BFlat5 = ASharp5;
		inline constexpr int32 B5 = 83;
		inline constexpr int32 CFlat6 = B5;

		inline constexpr int32 C6 = 84;
		inline constexpr int32 BSharp5 = C6;
		inline constexpr int32 CSharp6 = 85;
		inline constexpr int32 DFlat6 = CSharp6;
		inline constexpr int32 D6 = 86;
		inline constexpr int32 DSharp6 = 87;
		inline constexpr int32 EFlat6 = DSharp6;
		inline constexpr int32 E6 = 88;
		inline constexpr int32 FFlat6 = E6;
		inline constexpr int32 F6 = 89;
		inline constexpr int32 ESharp6 = F6;
		inline constexpr int32 FSharp6 = 90;
		inline constexpr int32 GFlat6 = FSharp6;
		inline constexpr int32 G6 = 91;
		inline constexpr int32 GSharp6 = 92;
		inline constexpr int32 AFlat6 = GSharp6;
		inline constexpr int32 A6 = 93;
		inline constexpr int32 ASharp6 = 94;
		inline constexpr int32 BFlat6 = ASharp6;
		inline constexpr int32 B6 = 95;
		inline constexpr int32 CFlat7 = B6;

		inline constexpr int32 C7 = 96;
		inline constexpr int32 BSharp6 = C7;
		inline constexpr int32 CSharp7 = 97;
		inline constexpr int32 DFlat7 = CSharp7;
		inline constexpr int32 D7 = 98;
		inline constexpr int32 DSharp7 = 99;
		inline constexpr int32 EFlat7 = DSharp7;
		inline constexpr int32 E7 = 100;
		inline constexpr int32 FFlat7 = E7;
		inline constexpr int32 F7 = 101;
		inline constexpr int32 ESharp7 = F7;
		inline constexpr int32 FSharp7 = 102;
		inline constexpr int32 GFlat7 = FSharp7;
		inline constexpr int32 G7 = 103;
		inline constexpr int32 GSharp7 = 104;
		inline constexpr int32 AFlat7 = GSharp7;
		inline constexpr int32 A7 = 105;
		inline constexpr int32 ASharp7 = 106;
		inline constexpr int32 BFlat7 = ASharp7;
		inline constexpr int32 B7 = 107;
		inline constexpr int32 CFlat8 = B7;

		inline constexpr int32 C8 = 108;
		inline constexpr int32 BSharp7 = C8;
		inline constexpr int32 CSharp8 = 109;
		inline constexpr int32 DFlat8 = CSharp8;
		inline constexpr int32 D8 = 110;
		inline constexpr int32 DSharp8 = 111;
		inline constexpr int32 EFlat8 = DSharp8;
		inline constexpr int32 E8 = 112;
		inline constexpr int32 FFlat8 = E8;
		inline constexpr int32 F8 = 113;
		inline constexpr int32 ESharp8 = F8;
		inline constexpr int32 FSharp8 = 114;
		inline constexpr int32 GFlat8 = FSharp8;
		inline constexpr int32 G8 = 115;
		inline constexpr int32 GSharp8 = 116;
		inline constexpr int32 AFlat8 = GSharp8;
		inline constexpr int32 A8 = 117;
		inline constexpr int32 ASharp8 = 118;
		inline constexpr int32 BFlat8 = ASharp8;
		inline constexpr int32 B8 = 119;
		inline constexpr int32 CFlat9 = B8;

		inline constexpr int32 C9 = 120;
		inline constexpr int32 BSharp8 = C9;
		inline constexpr int32 CSharp9 = 121;
		inline constexpr int32 DFlat9 = CSharp9;
		inline constexpr int32 D9 = 122;
		inline constexpr int32 DSharp9 = 123;
		inline constexpr int32 EFlat9 = DSharp9;
		inline constexpr int32 E9 = 124;
		inline constexpr int32 FFlat9 = E9;
		inline constexpr int32 F9 = 125;
		inline constexpr int32 ESharp9 = F9;
		inline constexpr int32 FSharp9 = 126;
		inline constexpr int32 GFlat9 = FSharp9;
		inline constexpr int32 G9 = 127;
	}
}
