/*
 * Extension.cpp - a Raspberry Pi Pico 2 with our CoPro ROM for Beebium: its settings, and starting and stopping it
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 * Licence: GPL-3.0
 *
 * As beebium/tube-pi/Extension.cpp. There is no debugger.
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

static const size_t MOST_ROM = 16 << 10;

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
		settings_ = read_settings();
		tube_ = std::make_unique<Tube>(settings_, read_rom(settings_.rom));
		socket_ = &context.get<beebium::TubeSocket>();
		socket_->install_backend(tube_.get());
		socket_->install_coprocessor(tube_.get());
		std::cout << "  An emulated Raspberry Pi Pico 2\n";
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
	}

	beebium::Coprocessor *coprocessor() override
	{
		return tube_.get();
	}

	beebium::TubeHostBackend *tube_backend() override
	{
		return tube_.get();
	}

	std::string cpu_name() const override
	{
		return "Cortex-M33";
	}

	uint64_t clock_hz() const override
	{
		return uint64_t(settings_.speed) * 1'000'000;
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
		const std::string check = setting("check", "off");
		if (check != "on" && check != "off")
		{
			throw std::runtime_error("pico2: check must be on or off");
		}
		settings.check = check == "on";
		settings.speed = std::stoi(setting("speed", "100"));
		if (settings.speed < 10 || settings.speed > 1000)
		{
			throw std::runtime_error("pico2: speed must be from 10 to 1000");
		}
		settings.rom = setting("rom", "");
		return settings;
	}

	static std::vector<uint8_t> read_rom(const std::string &path)
	{
		std::ifstream file(path, std::ios::binary);
		std::vector<uint8_t> rom((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		if (!file || rom.empty() || rom.size() > MOST_ROM)
		{
			throw std::runtime_error("pico2: could not read the ROM " + path);
		}
		return rom;
	}

	Settings settings_;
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
