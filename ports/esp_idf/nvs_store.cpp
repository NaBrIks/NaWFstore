// SPDX-FileCopyrightText: 2026 Oleg Kozhevnikov
// SPDX-License-Identifier: MIT
#include "NaWFstore/NvsProfileStore.hpp"
#include <NaWFstore/detail/Nwf1.hpp>
#if NAWFSTORE_WITH_NVS
#include <nvs.h>
#include <esp_err.h>
#include <algorithm>
#include <limits>

namespace NaWFstore
{
	namespace
	{
		using namespace detail::nwf1;

		esp_err_t read_blob(nvs_handle_t handle, const char *key, std::vector<uint8_t> &bytes)
		{
			size_t size = 0;
			auto error = nvs_get_blob(handle, key, nullptr, &size);
			if(error != ESP_OK) return error;

			if(size > max_blob) return ESP_ERR_NVS_INVALID_LENGTH;

			bytes.resize(size);
			return nvs_get_blob(handle, key, bytes.data(), &size);
		}

	}

	NvsProfileStore::NvsProfileStore(const char *name_space)
	  : namespace_(name_space ? name_space : "nawfstore")
	{
	}

	LoadResult NvsProfileStore::load(Config &config, std::string &error)
	{
		loaded_ = false;
		nvs_handle_t handle;
		const auto opened = nvs_open(namespace_.c_str(), NVS_READONLY, &handle);
		if(opened == ESP_ERR_NVS_NOT_FOUND)
		{
			generation_ = 0;
			active_slot_ = -1;
			loaded_ = true;
			error.clear();
			return LoadResult::missing;
		}

		if(opened != ESP_OK)
		{
			error = esp_err_to_name(opened);
			return LoadResult::error;
		}

		bool present = false, valid = false;
		uint64_t best = 0;
		int best_slot = -1;
		Config selected;
		for(int slot = 0; slot < 2; ++slot)
		{
			std::vector<uint8_t> bytes;
			const auto result = read_blob(handle, keys[slot], bytes);
			if(result == ESP_ERR_NVS_NOT_FOUND) continue;

			present = true;
			Config candidate;
			uint64_t generation = 0;
			if(result == ESP_OK && decode(bytes, candidate, generation) && generation > best)
			{
				valid = true;
				best = generation;
				best_slot = slot;
				selected = candidate;
			}
		}
		nvs_close(handle);
		if(present && !valid)
		{
			error = "nvs_configuration_invalid";
			return LoadResult::error;
		}

		generation_ = best;
		active_slot_ = best_slot;
		loaded_ = true;
		error.clear();
		if(valid) config = selected;

		return valid ? LoadResult::loaded : LoadResult::missing;
	}

	bool NvsProfileStore::save(const Config &config, std::string &error)
	{
		if(!loaded_ || generation_ == std::numeric_limits<uint64_t>::max())
		{
			error = "nvs_store_not_writable";
			return false;
		}

		if(!validate(config, error)) return false;

		const int slot = active_slot_ == 0 ? 1 : 0;
		const auto generation = generation_ + 1;
		const auto bytes = encode(config, generation);
		nvs_handle_t handle;
		auto result = nvs_open(namespace_.c_str(), NVS_READWRITE, &handle);
		if(result != ESP_OK)
		{
			error = esp_err_to_name(result);
			return false;
		}

		result = nvs_set_blob(handle, keys[slot], bytes.data(), bytes.size());
		if(result != ESP_OK)
		{
			nvs_close(handle);
			error = esp_err_to_name(result);
			return false;
		}

		std::vector<uint8_t> readback;
		result = nvs_commit(handle);
		if(result == ESP_OK)
		{
			for(unsigned attempt = 0; attempt < 3; ++attempt)
			{
				result = read_blob(handle, keys[slot], readback);
				if(result == ESP_OK && bytes == readback) break;
			}
		}

		nvs_close(handle);
		if(result != ESP_OK || bytes != readback)
		{
			// The slot may already be durable. Do not overwrite it from stale state.
			loaded_ = false;
			error = "nvs_save_uncertain";
			return false;
		}

		generation_ = generation;
		active_slot_ = slot;
		error.clear();
		return true;
	}

}
#endif
