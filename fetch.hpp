#pragma once

#define CPPHTTPLIB_OPENSSL_SUPPORT
#include <httplib.h>
#include <string>
#include <nlohmann/json.hpp>
#include <memory>

#ifdef SEND_FILE_
#include <fstream>
#include <sstream>
#include <filesystem>
#include <unordered_map>


std::unordered_map<std::string, std::string> mime_types = {
			{".txt", "text/plain"},
			{".html", "text/html"},
			{".css", "text/css"},
			{".csv", "text/csv"},
			{".js", "text/javascript"},
			{".json", "application/json"},
			{".xml", "application/xml"},
			{".bmp", "image/bmp"},
			{".gif", "image/gif"},
			{".ico", "image/vnd.microsoft.icon"},
			{".jpg", "image/jpeg"},
			{".png", "image/png"},
			{".svg", "image/svg+xml"},
			{".webp", "image/webp"},
			{".avif", "image/avif"},
			{".apng", "image/apng"},
			{".aac", "audio/aac"},
			{".mid", "audio/midi"},
			{".midi", "audio/x-midi"},
			{".mp3", "audio/mpeg"},
			{".oga", "audio/ogg"},
			{".opus", "audio/ogg"},
			{".wav", "audio/wav"},
			{".weba", "audio/webm"},
			{".avi", "video/x-msvideo"},
			{".mp4", "video/mp4"},
			{".mpeg", "video/mpeg"},
			{".ogv", "video/ogg"},
			{".webm", "video/webm"},
			{".bin", "application/octet-stream"},
			{".doc", "application/msword"},
			{".docx", "application/vnd.openxmlformats-officedocument.wordprocessingml.document"},
			{".gz", "application/gzip"},
			{".jar", "application/java-archive"},
			{".pdf", "application/pdf"},
			{".xls", "application/vnd.ms-excel"},
			{".xlsx", "application/vnd.openxmlformats-officedocument.spreadsheetml.sheet"},
			{".zip", "application/zip"},
			{".7z", "application/x-7z-compressed"},
			{".rar", "application/vnd.rar"},
			{".tar", "application/x-tar"}
};

nlohmann::json send_file(post_setting& setting, std::string file_path, std::string purpose)
{

	std::filesystem::path path = file_path;

	std::ifstream file_(file_path, std::ios::binary);

	if (!file_.is_open())
	{
		return {};
	}

	std::stringstream mid;
	mid << file_.rdbuf();
	std::string file = mid.str();

	httplib::UploadFormDataItems mime = {
		{"file", file, path.filename().string(), mime_types.count(path.extension().string()) ? mime_types[path.extension().string()] : "application/octet-stream"},
		{"purpose", purpose}
	};

	auto ret = setting.post_getter->Post(setting.upload_inner_url, *(setting.key), mime);

	if (ret)
	{
		try
		{
			return { { "body", nlohmann::json::parse(ret->body)}, {"status", ret->status} };
		}
		catch (const std::exception&)
		{
			return {ret->body};
		}

	}
	else
	{
		return { {"error_code", ret.error()} };
	}
}

#endif // SEND_FILE_


namespace fetch 
{

	class post_setting
	{
		std::shared_ptr<httplib::Client> post_getter = nullptr;
		std::shared_ptr <httplib::Headers> key = nullptr;
		std::string inner_url;
		nlohmann::json body = {
			{"messages", nlohmann::json::array()}
		};
	public:
		friend class post_config;
		friend nlohmann::json send_file(post_setting& setting, std::string file_path, std::string purpose);

		std::string upload_inner_url;

		void set_post(std::string url)
		{
			post_getter = std::make_shared<httplib::Client> (url);
		}

		void set_inner_url(std::string url)
		{
			inner_url = url;
		}

		void set_api_key(std::string api_key)
		{
			key = std::make_shared<httplib::Headers> (httplib::Headers{ {"Authorization", (std::string("Bearer ") + api_key)} });
		}

		void set_json_model(std::string model)
		{
			body["model"] = model;
		}

		void set_json_system(std::string content)
		{
			body["messages"].push_back(nlohmann::json::object({ {"role", "system"}, {"content", content} }));
		}
	};


	class post_config
	{
		std::shared_ptr<httplib::Client> post_getter = nullptr;
		std::shared_ptr <httplib::Headers> key = nullptr;
		std::string inner_url;
		nlohmann::json body;
	public:

		friend nlohmann::json send_post(post_config& config);

		void set_post_setting(post_setting& setting)
		{
			post_getter = setting.post_getter;
			key = setting.key;
			inner_url = setting.inner_url;
			body = setting.body;
		}
		

		void set_json_user(std::string content)
		{
			body["messages"].push_back(nlohmann::json::object({ {"role", "user"}, {"content", content} }));
		}

		void set_json_assistant(std::string content)
		{
			body["messages"].push_back(nlohmann::json::object({ {"role", "assistant"}, {"content", content} }));
		}
	};



	std::string check_api_return(nlohmann::json api_return)
	{
		if (api_return.contains("body"))
		{
			if (!api_return["body"].contains("choices")
				&& api_return["body"].contains("error")
				&& api_return["body"]["error"].contains("type")
				&& api_return["body"]["error"].contains("message"))
			{
				return std::string(api_return["body"]["error"]["type"]) + std::string(": ") + std::string(api_return["body"]["error"]["message"]);
			}
			else if (api_return["body"].contains("choices"))
				return "";
			return api_return;
		}
		return std::string("Https error code: '") + std::string(api_return["error_code"]) + "' . ";
	}


	nlohmann::json send_post(post_config &config)
	{
		std::string body = config.body.dump();

		auto ret = config.post_getter->Post(config.inner_url, *(config.key), body, "application/json");

		if (ret)
		{
			try {
				nlohmann::json ret_body = nlohmann::json::parse(ret->body);
				nlohmann::json returner = { { "body", ret_body}, {"status", ret->status} };
				config.set_json_assistant(std::string(returner["body"]["choices"][0]["message"]["content"]));
				return returner;
			}
			catch (const std::exception&) {
				return { { "body", ret->body}, {"status", ret->status} };
			}
		}
		else
		{
			return { {"error_code", ret.error()}};
		}
	}
}