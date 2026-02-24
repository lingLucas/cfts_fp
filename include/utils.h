#ifndef UTILS_H
#define UTILS_H

#include <vector>
#include <string>
#include <random>
#include <filesystem>
#include <opencv2/opencv.hpp>

namespace fs = std::filesystem;

// 读取目录下所有文件名（不包含 . 和 ..）
static inline int read_files_in_dir(
    const char* p_dir_name,
    std::vector<std::string>& file_names)
{
    try
    {
        file_names.clear();

        for (const auto& entry : fs::directory_iterator(p_dir_name))
        {
            if (entry.is_regular_file())
            {
                file_names.push_back(
                    entry.path().filename().string()
                    );
            }
        }
    }
    catch (const fs::filesystem_error&)
    {
        return -1;
    }

    return 0;
}

// 获取某个范围内的随机整数
static inline int get_random_int(int minThres = 0, int maxThres = 255)
{
    static std::random_device rd;
    static std::mt19937 gen(rd());
    std::uniform_int_distribution<> distrib(minThres, maxThres);
    return distrib(gen);
}

#endif // UTILS_H
