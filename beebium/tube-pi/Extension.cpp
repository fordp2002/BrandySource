/*
 * Extension.cpp - a Raspberry Pi with PiTubeDirect for Beebium: its settings, and starting and stopping it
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

static const size_t MOST_KERNEL = 4 << 20;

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
		tube_ = std::make_unique<Tube>(settings_, read_kernel(settings_.kernel));
		socket_ = &context.get<beebium::TubeSocket>();
		socket_->install_backend(tube_.get());
		socket_->install_coprocessor(tube_.get());
		std::cout << "  PiTubeDirect's Native ARM on an emulated Raspberry Pi " << settings_.model << "\n";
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
		return "Raspberry Pi";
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
		const std::string model = setting("model", "1");
		const std::string check = setting("check", "off");
		if ((model != "1" && model != "2") || (check != "on" && check != "off"))
		{
			throw std::runtime_error("pi: model must be 1 or 2, and check on or off");
		}
		settings.model = std::stoi(model);
		settings.check = check == "on";
		settings.speed = std::stoi(setting("speed", "100"));
		if (settings.speed < 10 || settings.speed > 1000)
		{
			throw std::runtime_error("pi: speed must be from 10 to 1000");
		}
		settings.kernel = setting("kernel", "");
		return settings;
	}

	static std::vector<uint8_t> read_kernel(const std::string &path)
	{
		std::ifstream file(path, std::ios::binary);
		std::vector<uint8_t> kernel((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
		if (!file || kernel.empty() || kernel.size() > MOST_KERNEL)
		{
			throw std::runtime_error("pi: could not read the kernel " + path);
		}
		return kernel;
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
