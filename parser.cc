#include <iostream>
#include <string>
#include <vector>
#include <boost/filesystem.hpp>
#include "util.hpp"

// html网页的路径
const std::string src_path = "data/input/";
const std::string output = "data/raw_html/raw.txt";

typedef struct DocInfo
{
    std::string title;   // 文档标题
    std::string content; // 文档内容
    std::string url;     // 文档在官网的 url
} DocInfo_t;

static bool ParseTitle(const std::string &file, std::string *title)
{
    std::size_t begin = file.find("<title>");
    if (begin == std::string::npos)
    {
        return false;
    }
    std::size_t end = file.find("</title>");
    if (end == std::string::npos)
    {
        return false;
    }

    begin += std::string("<title>").size();
    if (begin > end)
    {
        return false;
    }
    *title = file.substr(begin, end - begin);
    return true;
}

static bool ParseContent(const std::string &file, std::string *content)
{
    // 基于简单的状态机去标签
    enum status
    {
        LABLE,
        CONTENT
    };
    enum status s = LABLE;
    for (char c : file)
    {
        switch (s)
        {
        case LABLE:
            if (c == '>')
                s = CONTENT;
            break;
        case CONTENT:
            if (c == '<')
                s = LABLE;
            else
            {
                if (c == '\n')
                    c = ' ';
                content->push_back(c);
            }
            break;
        default:
            break;
        }
    }
    return true;
}

static bool ParseUrl(const std::string &file_path, std::string *url)
{
    std::string url_head = "https://www.boost.org/doc/libs/1_78_0/doc/html";
    std::string url_tail = file_path.substr(src_path.size());
    *url = url_head + url_tail;
    return true;
}

// 将 html 文件递归式的保存到 files_list 中
bool EnumFile(const std::string &src_path, std::vector<std::string> *files_list)
{
    namespace fs = boost::filesystem;
    fs::path root_path(src_path);
    if (!fs::exists(root_path))
    {
        std::cerr << src_path << " not exists " << std::endl;
        return false;
    }
    // 定义一个空的迭代器, 用来判断递归结束
    fs::recursive_directory_iterator end;
    for (fs::recursive_directory_iterator iter(root_path); iter != end; iter++)
    {
        if (!fs::is_regular_file(*iter))
        {
            continue;
        }
        if (iter->path().extension() != ".html")
        {
            continue;
        }
        // std::cout << "debug: " << iter->path().string() << std::endl;
        files_list->push_back(iter->path().string());
    }
    return true;
}

// for debug
// static void ShowDoc(const DocInfo_t doc)
// {
//     std::cout << "title: " << doc.title << std::endl;
//     std::cout << "content: " << doc.content << std::endl;
//     std::cout << "url: " << doc.url << std::endl;
// }

// 解析 files_list 中文档的内容
bool ParseHtml(const std::vector<std::string> &files_list, std::vector<DocInfo_t> *results)
{
    for (const std::string &file : files_list)
    {
        // 1. 读取文件, Read()
        std::string result;
        if (!ns_util::FileUtil::ReadFile(file, &result))
        {
            continue;
        }
        // 2. 解析指定的文件, 提取title
        DocInfo_t doc;
        if (!ParseTitle(result, &doc.title))
        {
            continue;
        }
        // 3. 解析指定的文件, 提取content
        if (!ParseContent(result, &doc.content))
        {
            continue;
        }
        // 4. 解析指定的文件路径, 构建url
        if (!ParseUrl(file, &doc.url))
        {
            continue;
        }
        results->push_back(std::move(doc));

        // for debug
        // ShowDoc(doc);
        // break;
    }
    return true;
}

// 保存解析后的文件到 output 中, 已 \3 为分割符
bool SaveHtml(const std::vector<DocInfo_t> &results, const std::string &output)
{
#define SEP '\3'
    std::ofstream out(output, std::ios::out | std::ios::binary);
    if (!out.is_open())
    {
        std::cerr << "open " << output << "failed!" << std::endl;
        return false;
    }
    // 写入文件
    for (auto &item : results)
    {
        std::string out_string;
        out_string += item.title;
        out_string += SEP;
        out_string += item.content;
        out_string += SEP;
        out_string += item.url;
        out_string += '\n';

        out.write(out_string.c_str(), out_string.size());
    }

    out.close();
    return true;
}

int main()
{
    std::vector<std::string> files_list;
    // 将 html 文件递归式的保存到 files_list 中
    if (!EnumFile(src_path, &files_list))
    {
        std::cerr << "Enum file name error! " << std::endl;
        return 1;
    }
    std::vector<DocInfo_t> result;
    // 解析 files_list 中文档的内容
    if (!ParseHtml(files_list, &result))
    {
        std::cerr << "Parse html error! " << std::endl;
        return 2;
    }
    // 保存解析后的文件到 output 中, 已 \3 为分割符
    if (!SaveHtml(result, output))
    {
        std::cerr << "Save html error! " << std::endl;
        return 3;
    }
    return 0;
}