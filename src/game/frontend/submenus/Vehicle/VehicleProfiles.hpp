#pragma once

#include "core/filemgr/FileMgr.hpp"
#include "core/frontend/manager/Localization.hpp"
#include "game/gta/data/Vehicles.hpp"

#include <algorithm>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string_view>
#include <shlwapi.h>
#include <wrl/client.h>
#include <xmllite.h>

#pragma comment(lib, "shlwapi.lib")
#pragma comment(lib, "xmllite.lib")

namespace YimMenu::Submenus::VehicleProfiles
{
	namespace fs = std::filesystem;
	using Json = nlohmann::json;
	inline constexpr DWORD MaxBytes = 64 * 1024;

	// Single vehicle only. Every imported field must have a native JSON equivalent.
	struct Field
	{
		const char* Ini;
		const wchar_t* Xml;
		const char* Native;
		std::int64_t Min;
		std::int64_t Max;
	};

	inline constexpr Field Fields[] = {
	    {"Model", L"/Vehicle/ModelHash", "vehicle_model_hash", 1, UINT32_MAX},
	    {"Primary", L"/Vehicle/VehicleProperties/Colours/Primary", "primary_color", 0, 255},
	    {"Secondary", L"/Vehicle/VehicleProperties/Colours/Secondary", "secondary_color", 0, 255},
	    {"Pearl", L"/Vehicle/VehicleProperties/Colours/Pearl", "pearlescent_color", 0, 255},
	    {"WheelColor", L"/Vehicle/VehicleProperties/Colours/Rim", "wheel_color", 0, 255},
	    {"Wheels", L"/Vehicle/VehicleProperties/WheelType", "wheel_type", -1, 12},
	    {"Tint", L"/Vehicle/VehicleProperties/WindowTint", "vehicle_window_tint", -1, 6},
	};

	inline void Require(bool valid)
	{
		if (!valid)
			throw std::invalid_argument("Invalid vehicle profile");
	}

	inline std::string_view Trim(std::string_view text)
	{
		const auto first = text.find_first_not_of(" \t\r\n");
		return first == text.npos ? std::string_view{} : text.substr(first, text.find_last_not_of(" \t\r\n") - first + 1);
	}

	inline void Assign(Json& result, const Field& field, std::string_view text)
	{
		text = Trim(text);
		const bool hex = text.starts_with("0x") || text.starts_with("0X");
		if (hex)
			text.remove_prefix(2);
		Require(!text.empty() && !result.contains(field.Native));
		std::int64_t number{};
		const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), number, hex ? 16 : 10);
		Require(error == std::errc{} && end == text.data() + text.size());
		if (&field == &Fields[0] && number < 0 && number >= INT32_MIN)
			number = static_cast<std::uint32_t>(number);
		Require(number >= field.Min && number <= field.Max);
		result[field.Native] = number;
	}

	inline Json ReadIni(std::string_view data)
	{
		if (data.starts_with("\xEF\xBB\xBF"))
			data.remove_prefix(3);
		Require(data.find('\0') == data.npos);
		Json result = Json::object();
		bool header = false;
		while (!data.empty())
		{
			const auto pos = data.find('\n');
			const auto line = Trim(data.substr(0, pos));
			data.remove_prefix(pos == data.npos ? data.size() : pos + 1);
			if (line.empty() || line.front() == ';' || line.front() == '#')
				continue;
			if (!header)
			{
				Require(line == "[Vehicle]");
				header = true;
				continue;
			}
			const auto split = line.find('=');
			Require(line.front() != '[' && split != line.npos && split > 0);
			const auto key = Trim(line.substr(0, split));
			for (const auto& field : Fields)
				if (key == field.Ini)
					Assign(result, field, line.substr(split + 1));
		}
		return result;
	}

	inline Json ReadXml(const std::string& data)
	{
		using Microsoft::WRL::ComPtr;
		ComPtr<IStream> input;
		input.Attach(SHCreateMemStream(reinterpret_cast<const BYTE*>(data.data()), static_cast<UINT>(data.size())));
		ComPtr<IXmlReader> reader;
		Require(input && SUCCEEDED(CreateXmlReader(IID_PPV_ARGS(&reader), nullptr)));
		Require(SUCCEEDED(reader->SetProperty(XmlReaderProperty_DtdProcessing, DtdProcessing_Prohibit))
		    && SUCCEEDED(reader->SetProperty(XmlReaderProperty_XmlResolver, 0))
		    && SUCCEEDED(reader->SetProperty(XmlReaderProperty_MaxElementDepth, 16))
		    && SUCCEEDED(reader->SetInput(input.Get())));
		Json result = Json::object();
		std::array<std::wstring, 16> paths;
		XmlNodeType type{};
		HRESULT status;
		while ((status = reader->Read(&type)) == S_OK)
		{
			UINT depth{};
			Require(SUCCEEDED(reader->GetDepth(&depth)));
			const wchar_t* text{};
			if (type == XmlNodeType_Element)
			{
				Require(depth < paths.size() && SUCCEEDED(reader->GetQualifiedName(&text, nullptr)));
				paths[depth] = (depth ? paths[depth - 1] : std::wstring{}) + L"/" + text;
				Require(depth || paths[0] == L"/Vehicle");
			}
			else if (type == XmlNodeType_Text && depth && depth <= paths.size())
			{
				for (const auto& field : Fields)
				{
					if (paths[depth - 1] != field.Xml)
						continue;
					UINT length{};
					Require(SUCCEEDED(reader->GetValue(&text, &length)) && length <= 32);
					Require(std::all_of(text, text + length, [](wchar_t c) { return c <= 127; }));
					std::string number;
					for (UINT i = 0; i < length; ++i)
						number += static_cast<char>(text[i]);
					Assign(result, field, number);
				}
			}
		}
		Require(status == S_FALSE);
		return result;
	}

	inline std::string Convert(const std::string& bytes, const fs::path& extension)
	{
		Require(!bytes.empty() && bytes.size() <= MaxBytes && (extension == ".ini" || extension == ".xml" || extension == ".json"));
		const bool exporting = extension == ".json";
		Json profile;
		if (exporting)
		{
			profile = Json::parse(bytes, [](int depth, Json::parse_event_t, Json&) {
				Require(depth <= 6);
				return true;
			});
		}
		else
			profile = extension == ".ini" ? ReadIni(bytes) : ReadXml(bytes);

		std::string ini = "[Vehicle]\r\n";
		for (const auto& field : Fields)
		{
			const auto it = profile.find(field.Native);
			if (it == profile.end())
				continue;
			Require(it->is_number_integer() && (!it->is_number_unsigned() || it->get<std::uint64_t>() <= UINT32_MAX)
			    && *it >= field.Min && *it <= field.Max);
			if (exporting)
				ini += std::format("{}={}\r\n", field.Ini, it->get<std::int64_t>());
		}
		const auto model = profile.at("vehicle_model_hash").get<joaat_t>();
		Require(std::ranges::find(g_VehicleHashes, model) != g_VehicleHashes.end());
		Require(profile.contains("primary_color") == profile.contains("secondary_color"));
		Require(profile.contains("pearlescent_color") == profile.contains("wheel_color"));
		return exporting ? ini : profile.dump(4);
	}

	inline bool ValidFile(const fs::path& path)
	{
		const auto name = path.stem().wstring();
		const auto ext = path.extension();
		if (path.has_parent_path() || (ext != ".ini" && ext != ".xml" && ext != ".json") || name.empty()
		    || name.size() > 64 || name.front() == L' ' || name.back() == L' ')
			return false;
		if (name.find_first_of(L"\\/:*?\"<>|.#") != name.npos)
			return false;
		if (!_wcsicmp(name.c_str(), L"CON") || !_wcsicmp(name.c_str(), L"PRN") || !_wcsicmp(name.c_str(), L"AUX")
		    || !_wcsicmp(name.c_str(), L"NUL") || (name.size() == 4 && iswdigit(name[3]) && (!_wcsnicmp(name.c_str(), L"COM", 3) || !_wcsnicmp(name.c_str(), L"LPT", 3))))
			return false;
		return std::ranges::all_of(name, [](wchar_t c) { return c >= L' ' && c != L'$'; });
	}

	inline fs::path Directory()
	{
		auto root = FileMgr::GetProjectFolder(".").Path();
		if (root.filename() == L".")
			root = root.parent_path();
		Require(GetDriveTypeW(root.root_path().c_str()) == DRIVE_FIXED);
		Require(!(GetFileAttributesW(root.c_str()) & FILE_ATTRIBUTE_REPARSE_POINT));
		const auto directory = root / L"saved_json_vehicles";
		fs::create_directory(directory);
		const auto flags = GetFileAttributesW(directory.c_str());
		Require(flags != INVALID_FILE_ATTRIBUTES && (flags & FILE_ATTRIBUTE_DIRECTORY) && !(flags & FILE_ATTRIBUTE_REPARSE_POINT));
		return directory;
	}

	inline std::string Utf8(const fs::path& path)
	{
		const auto text = path.u8string();
		return {text.begin(), text.end()};
	}

	inline bool ConvertFile(const fs::path& name)
	{
		Require(ValidFile(name));
		const auto source = Directory() / name;
		auto destination = source;
		destination.replace_extension(name.extension() == ".json" ? ".ini" : ".json");
		const auto file = CreateFileW(source.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
		Require(file != INVALID_HANDLE_VALUE);
		std::unique_ptr<void, decltype(&CloseHandle)> handle(file, CloseHandle);
		BY_HANDLE_FILE_INFORMATION info{};
		Require(GetFileType(file) == FILE_TYPE_DISK && GetFileInformationByHandle(file, &info)
		    && !(info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_OFFLINE))
		    && info.nNumberOfLinks == 1 && !info.nFileSizeHigh && info.nFileSizeLow <= MaxBytes);
		std::string bytes(info.nFileSizeLow, '\0');
		DWORD count{};
		Require(ReadFile(file, bytes.data(), info.nFileSizeLow, &count, nullptr) && count == bytes.size());
		const auto result = Convert(bytes, name.extension());
		std::ofstream out(destination, std::ios::binary | std::ios::noreplace);
		if (!out)
			return false;
		out << result;
		out.close();
		Require(out.good());
		return true;
	}

	inline bool Draw()
	{
		static std::vector<fs::path> entries;
		static fs::path selected;
		static const char* status = nullptr;
		static bool refresh = true;
		if (!ImGui::CollapsingHeader(Localization::TrWithId("Vehicle file conversion", "VehicleProfiles").c_str()))
			return false;
		try
		{
			ImGui::TextWrapped("%s", TR("Import a single [Vehicle] INI or Menyoo XML as JSON. Export JSON as INI. Only the model, indexed paint, wheels and window tint are converted."));
			ImGui::TextWrapped("%s", TR("Use the saved_json_vehicles root folder. Maximum file size is 64 KiB. Existing files are kept."));
			if (ImGui::Button(TR("Copy folder path")))
				ImGui::SetClipboardText(Utf8(Directory()).c_str());
			const bool scan = ImGui::Button(TR("Scan vehicle files"));
			if (scan || refresh)
			{
				if (scan)
					status = nullptr;
				refresh = false;
				entries.clear();
				selected.clear();
				for (const auto& entry : fs::directory_iterator(Directory()))
				{
					const auto name = entry.path().filename();
					const auto flags = GetFileAttributesW(entry.path().c_str());
					if (ValidFile(name) && !(flags & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT | FILE_ATTRIBUTE_OFFLINE)))
						entries.push_back(name);
					if (entries.size() >= 256)
						break;
				}
				std::ranges::sort(entries);
				if (entries.empty())
					status = "No vehicle files found.";
			}
			ImGui::SetNextItemWidth(-1.f);
			if (ImGui::BeginCombo("##profile", selected.empty() ? TR("Select") : Utf8(selected).c_str()))
			{
				for (const auto& name : entries)
					if (ImGui::Selectable(Utf8(name).c_str(), selected == name))
					{
						selected = name;
						status = nullptr;
					}
				ImGui::EndCombo();
			}
			const bool exporting = selected.extension() == ".json";
			if (!selected.empty() && ImGui::Button(exporting ? TR("Export to INI") : TR("Import as JSON")))
			{
				const bool saved = ConvertFile(selected);
				refresh = saved;
				status = saved ? "Converted file saved." : "Cannot create the output file. Check its name and folder permissions.";
				return saved && !exporting;
			}
		}
		catch (const std::exception&)
		{
			status = "Cannot read this profile. Check the file, model and supported fields.";
		}
		if (status)
			ImGui::TextWrapped("%s", TR(status));
		return false;
	}
}
