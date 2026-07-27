#include <iostream>
#include <vector>
#include <sstream>
#include "fetch.hpp"
#include <fstream>
#include <cstdio>
#include <cctype>
//#include <tchar.h>

using namespace fetch;




std::string get_env_apiKey(std::string env)
{
	char* env_ptr = nullptr;
	size_t size = 0;
	_dupenv_s(&env_ptr, &size, env.c_str());
	if (env_ptr == nullptr)
		throw std::runtime_error(std::string("Can not find api key in '") + env + std::string("' ."));
	std::string ret = env_ptr;
	free(env_ptr);
	return ret;
}


typedef struct _splitCmd 
{
	std::string r_type;
	std::string main_txt;
} splitCmd;

splitCmd read_rCmd(std::string& rCmd)
{
	splitCmd cmd;
	rCmd.erase(0, rCmd.find_first_not_of(" \r\n\t\f"));
	size_t line_end_first = rCmd.find_first_of("\r\n");
	if (line_end_first != std::string::npos)
	{
		size_t line_len = 1;
		if (rCmd[line_end_first] == '\r' && line_end_first + 1 < rCmd.size() && rCmd[line_end_first + 1] == '\n')
			line_len = 2;
		cmd.r_type = rCmd.substr(0, line_end_first);
		cmd.main_txt = rCmd.substr(line_end_first + line_len);
	}
	else
	{
		cmd.r_type = rCmd;
		cmd.main_txt = "";
	}
	return cmd;
}

std::string read_file(std::string filename)
{
	std::string reader;
	std::string line;

	std::ifstream file(filename, std::ios::in);
	if (!file.is_open()) throw std::runtime_error("Cannot open file: '" + filename + "'");
	while (std::getline(file, line)) reader += line + "\n";
	file.close();
	return reader;
}


std::vector<std::string> getl(std::string str)
{
	std::vector<std::string> ret;
	std::istringstream getter(str);
	
	std::string adder;
	while (std::getline(getter, adder))
	{
		ret.push_back(adder);
	}
	return ret;
}

std::string popener(std::string code)
{
	std::string ret;
	FILE* file_popen = _popen(code.c_str(), "r");
	if (file_popen == NULL)
	{
		return "";
	}

	char b[4096];
	size_t b_r = 0;
	while ((b_r = fread(b, 1, sizeof(b), file_popen)) > 0)
	{
		ret.append(b, b_r);
	}
	_pclose(file_popen);
	return ret;
}

std::string use_popen(std::string r_code, int step)
{
	splitCmd cmd = read_rCmd(r_code);
	std::string code = cmd.r_type;
	std::string docker_cmd = "docker run --rm -it --read-only --mount type=bind,source=C:/,target=/Win-C,readonly ";
	if (code == "python/output")
	{
		std::cout << "Step " << step << ", using python." << std::endl;
		std::ofstream file("ring\\src\\srcfiles\\pyfiles\\Ai_python_temp.py");
		if (!file.is_open()) throw std::runtime_error("Cannot open file 'Ai_python_temp.py' ");
		file << cmd.main_txt;
		file.close();
		//return popener(R"(&"ring\src\programs\python\python.exe" -c ")" + r_code.substr(r_code.find("python/output" + 14)) + R"(" 2>&1)");
		return popener(docker_cmd + "--tmpfs /root python:3.13-alpine python ring\\src\\srcfiles\\pyfiles\\Ai_python_temp.py 2>&1");
	}
	else if (code == "ask/writable-path")
	{
		std::cout << "Step " << step << ", allow us to write in '" << cmd.main_txt << "' (y/N): ";
		std::string user_input;
		std::cin >> user_input;
		for (char &ch: user_input)
			ch = tolower(static_cast<unsigned char> (ch));
		if (user_input == "y" || user_input == "yes")
		{
			docker_cmd += "--mount type=bind,source=" + cmd.main_txt + ",target=" + cmd.main_txt + " ";
			return "Successfully obtained write access. ";
		}
		else return "Failed to obtain write access. ";
	}
	else if (code == "shell")
	{
		std::cout << "Step " << step << ", using shell." << std::endl;

		std::ofstream file("ring\\src\\srcfiles\\shellfiles\\Ai_shell_temp.bat");
		if (!file.is_open()) throw std::runtime_error("Cannot open file 'Ai_shell_temp.bat' ");
		file << cmd.main_txt;
		file.close();


		std::vector<std::string> shell_v = getl(cmd.main_txt);
		std::vector<std::string> whitelist = getl(read_file(R"(ring\src\srcfiles\terminal_whitelist.txt)"));
		for (std::string s : shell_v)
		{
			bool forbidden = true;

			size_t f = s.find(" ");
			std::string r;
			if (f == std::string::npos) r = s;
			else r = s.substr(0, f);

			for (std::string i : whitelist)
			{
				if (r == i)
				{
					forbidden = false;
					break;
				}
			}
			if (forbidden)
				return "error: cannot use shell command '" + r + "' , it is forbidden. ";
		}
		return popener("ring\\src\\srcfiles\\shellfiles\\Ai_shell_temp.bat 2>&1");
	}
	else if (code == "memory/add")
	{
		std::cout << "Step " << step << ", updating memory." << std::endl;

		if (cmd.main_txt.size() >= 200) return "Can not append more than two hundred characters";
		std::ofstream file("ring\\src\\memories\\memory.md", std::ios::app);
		if (!file.is_open()) throw std::runtime_error("Cannot open file 'memory.md' ");
		file << cmd.main_txt;
		file.close();
		return "Memory update success. ";
	}
	else
	{
		//std::cout << "Step " << step << ", error: Unknown format '" << code << "' . \ntext: \n" << cmd.main_txt << std::endl;
		//return "Unknown format: " + code;
		throw std::runtime_error("Unknown format : '" + code + "' . \ntext: \n" + cmd.main_txt);
	}
}

std::string del_think(std::string str)
{
	size_t tkink = str.find("</think>");
	if (tkink != std::string::npos)
	{
		return str.substr(tkink + 8);
	}
	else
	{
		return str;
	}
}

int main()
{
	try {
		popener("docker desktop start");

		//TCHAR prog_path[MAX_PATH];

		SetConsoleOutputCP(65001);
		SetConsoleCP(65001);
		//GetModuleFileName(NULL, prog_path, MAX_PATH);
		//_tcsrchr(prog_path, _T('\\'))[1] = _T('\0');
		//SetDllDirectory((std::wstring(prog_path) + _T("ring\\src\\srcfiles\\libs")).c_str());

		nlohmann::json configs = nlohmann::json::parse(read_file("ring\\src\\srcfiles\\configs.json"));
		post_setting setting;
		setting.set_post(configs["api"]["url_first"]);
		setting.set_api_key(get_env_apiKey(configs["api"]["key"]));
		setting.set_inner_url(configs["api"]["url_last"]);
		setting.set_json_model(configs["api"]["model"]);
		setting.set_json_system(read_file("ring\\src\\srcfiles\\system.md"));

		post_config config;
		config.set_post_setting(setting);

		std::string user_input;

		std::cout << "Please enter some thing: " << std::endl;
		std::getline(std::cin, user_input);
		config.set_json_user(user_input);
		nlohmann::json json_ret = send_post(config);
		std::string rets;
		std::string code;
		if ((rets = check_api_return(json_ret)) == "")
		{
			code = del_think(json_ret["body"]["choices"][0]["message"]["content"]);
		}
		else
			throw std::runtime_error(rets);

		bool normal_finished = false;
		for (short i = 0; i < 20; i++)
		{
			splitCmd cmd = read_rCmd(code);
			if (cmd.r_type == "return")
			{
				std::cout << "\nai's return: \n" << cmd.main_txt << std::endl;
				normal_finished = true;
				break;
			}
			config.set_json_user(use_popen(code, i + 1));
			nlohmann::json json_ret = send_post(config);
			if ((rets = check_api_return(json_ret)) == "")
			{
				code = del_think(json_ret["body"]["choices"][0]["message"]["content"]);
			}
			else
				throw std::runtime_error(rets);
		}
		if (!normal_finished)
			std::cout << "The agent loop runs 20 times, so it breaks." << std::endl;
	}
	catch (const std::exception& e) {
		std::cout << e.what() << std::endl;
	}
}