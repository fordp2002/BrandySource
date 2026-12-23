/*
 * Extension.cpp - a 68000, 68010, 68020 or 68030 co-processor for Beebium: its settings, and starting and stopping it
 *
 * Machine-generated: written by Claude Opus 5.6 (claude-opus-5-6), 22 December 2026.
 *
 * Copyright 2026 Simon Ellwood
 * Copyright 2026 James Sargent <acheton1984@letterboxes.org>
 *
 * This file is part of BrandySource's 68000 co-processor, a plugin for Beebium.
 *
 * This program is free software: you can redistribute it and/or modify it under the terms of the GNU General
 * Public License as published by the Free Software Foundation, either version 3 of the License, or (at your
 * option) any later version. It is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY;
 * without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU
 * General Public License for more details. You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 * Modelled on James Sargent's AESulator, Beebium's ARM Evaluation System.
 */

#include "Clock.hpp"
#include "Debug.hpp"

#include <beebium/extension/ConfigValidation.hpp>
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
		std::vector<uint8_t> rom = read_rom(settings.rom);
		ula_ = std::make_unique<beebium::TubeUla>();
		tube_ = std::make_unique<Tube>(settings, *ula_);
		tube_->board().set_rom(std::move(rom));
		tube_->reset();
		debug_ = std::make_unique<Debug>(*tube_);
		socket_ = &context.get<beebium::TubeSocket>();
		socket_->install_backend(ula_.get());
		socket_->install_coprocessor(tube_.get());
		std::cout << "  " << settings.cpu << (settings.fpu ? " and 68882" : "") << " (" << settings.clock / 1000.0 << " MHz) coprocessor, " << settings.ram << " MB\n";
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
		debug_.reset();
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

	beebium::CpuDebugTarget *debug_target() override
	{
		return debug_.get();
	}

	std::string cpu_name() const override
	{
		return read_settings().cpu;
	}

	uint64_t clock_hz() const override
	{
		return beebium::nominal_clock_hz(Tube::timing(read_settings().clock));
	}

private:
	std::string setting(const char *key, const std::string &otherwise) const
	{
		const auto value = config_value(key);
		return value ? std::string(*value) : otherwise;
	}

	/* A value that is not one of those allowed stops the machine from starting */
	int number(const char *key, const std::string &otherwise, std::initializer_list<int> allowed) const
	{
		const std::string text = setting(key, otherwise);
		for (int value : allowed)
		{
			if (text == std::to_string(value))
			{
				return value;
			}
		}
		throw std::runtime_error(std::string("68000: ") + key + " cannot be " + text);
	}

	Settings read_settings() const
	{
		Settings settings;
		settings.cpu = std::to_string(number("cpu", "68000", {68000, 68010, 68020, 68030}));
		const std::string clock = setting("clock", "8");
		const std::string problem = clock_problem(settings.cpu, clock);
		if (!problem.empty())
		{
			throw std::runtime_error("68000: " + problem);
		}
		settings.clock = clock_khz(clock);
		settings.ram = number("ram", "4", {1, 4, 16});
		settings.fpu = number("fpu", "0", {0, 68882}) != 0;
		if (settings.fpu && settings.cpu < "68020")
		{
			throw std::runtime_error("68000: a " + settings.cpu + " cannot have an FPU");
		}
		settings.rom = setting("rom", "");
		return settings;
	}

	static std::vector<uint8_t> read_rom(const std::string &path)
	{
		std::ifstream file(path, std::ios::binary);
		std::vector<uint8_t> rom((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		if (!file || rom.empty())
		{
			throw std::runtime_error("68000: could not read the ROM " + path);
		}
		if (!Board::rom_size_is_good(rom.size()))
		{
			throw std::runtime_error("68000: " + path + " is " + std::to_string(rom.size())
				+ " bytes. A ROM must be 16, 32 or 64 KB");
		}
		return rom;
	}

	std::unique_ptr<beebium::TubeUla> ula_;
	std::unique_ptr<Tube> tube_;
	std::unique_ptr<Debug> debug_;
	beebium::TubeSocket *socket_ = nullptr;
};

/* Beebium's loader calls this, and owns what it returns */
extern "C" BEEBIUM_PLUGIN_EXPORT beebium::Extension *beebium_create_extension(const beebium::ExtensionManifest &manifest)
{
	auto *extension = new ::Extension();
	extension->set_manifest(manifest);
	return extension;
}

/* Beebium calls this before it makes the machine, with every setting filled in. The manifest cannot say that a speed
   is only for some of the CPUs. */
extern "C" BEEBIUM_PLUGIN_EXPORT void beebium_validate_extension_config(const beebium::ExtensionManifest &,
	const std::map<std::string, std::string> &config, const std::map<std::string, std::vector<std::string>> &,
	std::vector<beebium::ConfigDiagnostic> &diagnostics)
{
	const auto cpu = config.find("cpu");
	const auto clock = config.find("clock");
	if (cpu == config.end() || clock == config.end())
	{
		return;
	}
	const std::string problem = clock_problem(cpu->second, clock->second);
	if (!problem.empty())
	{
		diagnostics.push_back({"clock", problem});
	}
}
