/*
 * Extension.cpp - the PC's own CPU as a co-processor for Beebium: its settings, and starting and stopping it
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * As beebium/tube-68000/Extension.cpp. There is no debugger.
 */

#include "Tube.hpp"

#include <beebium/extension/CoprocessorExtension.hpp>
#include <beebium/extension/ExtensionContext.hpp>
#include <beebium/extension/ExtensionManifest.hpp>
#include <beebium/tube/TubeSocket.hpp>

#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <stdexcept>

class Extension : public beebium::CoprocessorExtension
{
public:
	~Extension() override
	{
		shutdown();
	}

	std::span<const std::string_view> attaches_to() const override
	{
		static constexpr std::string_view points[] = {"tube"};
		return points;
	}

	std::span<const std::string_view> provides() const override
	{
		return {};
	}

	void init(beebium::ExtensionContext &context) override
	{
		const Settings settings = read_settings();
		const std::vector<uint8_t> rom = read_rom(settings.rom);
		ula_ = std::make_unique<beebium::TubeUla>();
		tube_ = std::make_unique<Tube>(settings, rom, *ula_);
		tube_->reset();
		socket_ = &context.get<beebium::TubeSocket>();
		socket_->install_backend(ula_.get());
		socket_->install_coprocessor(tube_.get());
		std::cout << "  " << cpu_name() << " coprocessor, the PC's own CPU, " << settings.ram << " MB\n";
	}

	void shutdown() override
	{
		if (socket_ == nullptr)
		{
			return;
		}
		socket_->remove_coprocessor();
		socket_->install_backend(nullptr);
		socket_ = nullptr;
		tube_.reset();
		ula_.reset();
	}

	beebium::Coprocessor *coprocessor() override
	{
		return tube_.get();
	}

	beebium::TubeHostBackend *tube_backend() override
	{
		return ula_.get();
	}

	std::string cpu_name() const override
	{
		return "AMD64";
	}

	/* Its highest, in kHz in the file. This is only to be shown. */
	uint64_t clock_hz() const override
	{
		std::ifstream file("/sys/devices/system/cpu/cpu0/cpufreq/cpuinfo_max_freq");
		uint64_t khz = 0;
		return file >> khz ? khz * 1000 : 1'000'000'000;
	}

private:
	std::string setting(const char *key, const std::string &otherwise) const
	{
		const auto value = config_value(key);
		return value ? std::string(*value) : otherwise;
	}

	/* A value that is not one of those allowed stops the machine from starting */
	Settings read_settings() const
	{
		Settings settings;
		const std::string ram = setting("ram", "64");
		if (ram != "4" && ram != "16" && ram != "64")
		{
			throw std::runtime_error("amd64: ram cannot be " + ram);
		}
		settings.ram = std::stoi(ram);
		settings.rom = setting("rom", "");
		return settings;
	}

	static std::vector<uint8_t> read_rom(const std::string &path)
	{
		std::ifstream file(path, std::ios::binary);
		std::vector<uint8_t> rom((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		if (!file || rom.empty())
		{
			throw std::runtime_error("amd64: could not read the ROM " + path);
		}
		if (rom.size() != 0x4000 && rom.size() != 0x8000 && rom.size() != 0x10000)
		{
			throw std::runtime_error("amd64: " + path + " is " + std::to_string(rom.size())
				+ " bytes. A ROM must be 16, 32 or 64 KB");
		}
		return rom;
	}

	std::unique_ptr<beebium::TubeUla> ula_;
	std::unique_ptr<Tube> tube_;
	beebium::TubeSocket *socket_ = nullptr;
};

/* Beebium's loader calls this, and owns what it returns */
extern "C" BEEBIUM_PLUGIN_EXPORT beebium::Extension *beebium_create_extension(const beebium::ExtensionManifest &manifest)
{
	auto *extension = new ::Extension();
	extension->set_manifest(manifest);
	return extension;
}
