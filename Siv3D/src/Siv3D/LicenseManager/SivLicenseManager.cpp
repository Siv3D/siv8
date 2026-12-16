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

# include <Siv3D/LicenseManager.hpp>
# include <Siv3D/FileSystem.hpp>
# include <Siv3D/TextFileWriter.hpp>
# include <Siv3D/System.hpp>
# include <Siv3D/LicenseManager/ILicenseManager.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/CacheDirectory/CacheDirectory.hpp>

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static std::string XML_Br_Escape(const std::string_view s)
		{
			std::string result;

			result.reserve(s.size());

			for (const char ch : s)
			{
				switch (ch)
				{
				case U'&':
					result.append("&amp;");
					break;
				case U'<':
					result.append("&lt;");
					break;
				case U'>':
					result.append("&gt;");
					break;
				case U'\"':
					result.append("&quot;");
					break;
				case U'\'':
					result.append("&apos;");
					break;
				case U'\n':
					result.append("<br>");
					break;
				default:
					result.push_back(static_cast<char>(ch));
					break;
				}
			}

			return result;
		}

		constexpr static std::string_view Header =
R"(<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<title>Licenses</title>
<style>
body		{ background-color: #f9f9f9; font-family: 'Segoe UI','Helvetica Neue','Arial','Hiragino Kaku Gothic ProN','Hiragino Sans','Meiryo',sans-serif; }
h3			{ color: #333333; text-align: center; font-size: 28px; }
div			{ font-size: 14px; line-height: 2; word-wrap: break-word; }
div.c0		{ color: #333333; text-align: center; font-size: 20px; }
div.c1		{ padding-bottom: 8px; color: #555555; text-align: center; font-size: 12px; }
div.c2		{ padding-bottom: 24px; color: #888888; text-align: center; font-size: 9px; }
</style>
</head>
<body>
<h3>Licenses</h3>)";

		constexpr static std::string_view Footer =
R"-(<br>
</body>
</html>)-";

		constexpr static std::string_view DivEnd = "</div>\n";

		constexpr static std::string_view LicenseC0 = R"-(<div class="c0">)-";

		constexpr static std::string_view LicenseC1 = R"-(<div class="c1">)-";

		constexpr static std::string_view LicenseC2 = R"-(<div class="c2">)-";

		[[nodiscard]]
		static bool WriteLicenses(TextFileWriter& writer)
		{
			if (not writer.writeUTF8(Header))
			{
				return false;
			}

			const auto writeDiv = [&writer](const std::string_view tag, const std::string_view text)
			{
				return (writer.writelnUTF8(tag)
					&& writer.writelnUTF8(XML_Br_Escape(text))
					&& writer.writelnUTF8(DivEnd));
			};

			for (const auto& license : LicenseManager::EnumLicenses())
			{
				if ((not writeDiv(LicenseC0, license.title))
					|| (not writeDiv(LicenseC1, license.copyright))
					|| (not writeDiv(LicenseC2, license.text)))
				{
					return false;
				}
			}

			return writer.writeUTF8(Footer);
		}
	}

	namespace LicenseManager
	{		
		////////////////////////////////////////////////////////////////
		//
		//	SetApplicationLicense
		//
		////////////////////////////////////////////////////////////////

		void SetApplicationLicense(const String& applicationName, const LicenseInfo& license)
		{
			SIV3D_ENGINE(LicenseManager)->setApplicationLicense(applicationName, license);
		}
		
		////////////////////////////////////////////////////////////////
		//
		//	AddLicense
		//
		////////////////////////////////////////////////////////////////

		void AddLicense(const LicenseInfo& license)
		{
			SIV3D_ENGINE(LicenseManager)->addLicense(license);
		}
		
		////////////////////////////////////////////////////////////////
		//
		//	EnumLicenses
		//
		////////////////////////////////////////////////////////////////

		const Array<LicenseInfo>& EnumLicenses() noexcept
		{
			return SIV3D_ENGINE(LicenseManager)->enumLicenses();
		}
		
		////////////////////////////////////////////////////////////////
		//
		//	EnableDefaultTrigger
		//
		////////////////////////////////////////////////////////////////

		void EnableDefaultTrigger() noexcept
		{
			SIV3D_ENGINE(LicenseManager)->setDefaultTriggerEnabled(true);
		}
		
		////////////////////////////////////////////////////////////////
		//
		//	DisableDefaultTrigger
		//
		////////////////////////////////////////////////////////////////

		void DisableDefaultTrigger() noexcept
		{
			SIV3D_ENGINE(LicenseManager)->setDefaultTriggerEnabled(false);
		}
		
		////////////////////////////////////////////////////////////////
		//
		//	ShowInBrowser
		//
		////////////////////////////////////////////////////////////////

		void ShowInBrowser()
		{
			const String& applicationName = SIV3D_ENGINE(LicenseManager)->getApplicationName();
			const FilePath path = (CacheDirectory::Apps(applicationName) + U"Licenses.html");
			TextFileWriter writer{ path };

			if (not writer)
			{
				return;
			}

			const bool written = WriteLicenses(writer);
			const bool closed = writer.close();
			if (written && closed)
			{
				System::OpenInBrowser(path);
			}
		}
	}
}
