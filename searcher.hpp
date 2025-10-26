#pragma once

#include <algorithm>
#include <jsoncpp/json/json.h>
#include "index.hpp"
#include "util.hpp"

namespace ns_searcher
{
    struct InvertedElemPrint
    {
        uint64_t doc_id;
        int weight;
        std::vector<std::string> words;
        InvertedElemPrint() : doc_id(0), weight(0) {}
    };

    class Searcher
    {
    private:
        ns_index::Index *index;

    public:
        Searcher() {}
        ~Searcher() {}

    public:
        void InitSearcher(const std::string &input)
        {
            // 1. 获取或创建index对象
            index = ns_index::Index::GetInstance();
            // std::cout << "获取index单例成功..." << std::endl;
            LOG(NARMAL, "获取index单例成功...");
            // 2. 根据index对象创建索引
            index->BuildIndex(input);
            // std::cout << "建立正排和倒排索引成功..." << std::endl;
            LOG(NARMAL, "建立正排和倒排索引成功...");
        }

        // query: 搜索的关键字
        // json_string: 返回的搜索结果
        void Search(const std::string &query, std::string *json_string)
        {
            // 1. [分词]: 对query按照Searcher的要求进行分词
            std::vector<std::string> words;
            ns_util::JiebaUtil::CutString(query, &words);
            // 2. [触发]: 根据分词的各个"词", 进行index查找
            // ns_index::InvertedList inverted_list_all;
            std::vector<InvertedElemPrint> inverted_list_all;
            std::unordered_map<uint64_t, InvertedElemPrint> tokens_map;

            for (std::string word : words)
            {
                boost::to_lower(word);

                ns_index::InvertedList *inverted_list = index->GetInverstedList(word);
                if(nullptr == inverted_list)
                {
                    continue;
                }
                // inverted_list_all.insert(inverted_list_all.end(), inverted_list->begin(), inverted_list->end());
                for(const auto& elem : *inverted_list)
                {
                    auto &item = tokens_map[elem.doc_id];
                    item.doc_id = elem.doc_id;
                    item.weight += elem.weight;
                    item.words.push_back(elem.word);
                }
            }
            for(const auto &item : tokens_map)
            {
                inverted_list_all.push_back(std::move(item.second));
            }
            // 3. [合并排序]: 汇总查找结果, 根据相关性(weight)降序排序
            // std::sort(inverted_list_all.begin(), inverted_list_all.end(),
            //           [](const ns_index::InvertedElem &e1, const ns_index::InvertedElem &e2)
            //           {
            //               return e1.weight > e2.weight;
            //           });

            std::sort(inverted_list_all.begin(), inverted_list_all.end(),
                      [](const InvertedElemPrint& e1, const InvertedElemPrint& e2)
                      {
                          return e1.weight > e2.weight;
                      });
            // 4. [构建]: 根据查找的结果, 构建json串 --> jsoncpp
            Json::Value root;
            for (auto &item : inverted_list_all)
            {
                ns_index::DocInfo *doc = index->GetForwardIndex(item.doc_id);
                if (nullptr == doc)
                {
                    continue;
                }
                Json::Value elem;
                elem["title"] = doc->title;
                elem["content"] = GetDesc(doc->content, item.words[0]);
                elem["url"] = doc->url;

                root.append(elem);
            }
            // Json::StyledWriter writer;
            Json::FastWriter writer;
            *json_string = writer.write(root);
        }

        std::string GetDesc(const std::string &html_content, const std::string &word)
        {
            int prev_step = 50;
            int next_step = 100;
            // 找到第一次出现的位置
            auto iter = std::search(html_content.begin(), html_content.end(), word.begin(), word.end(),
                                    [](int x, int y)
                                    {
                                        return (std::tolower(x) == std::tolower(y));
                                    });
            if (iter == html_content.end())
            {
                return "None";
            }
            int pos = std::distance(html_content.begin(), iter);
            // 获取start, end
            int start = 0;
            int end = html_content.size() - 1;
            // 如果之前有50个字符, 则更新位置
            if (pos > start + prev_step)
                start = pos - prev_step;
            if (pos < end - next_step)
                end = pos + next_step;
            // 截取子串
            if (start >= end)
                return "None";
            return html_content.substr(start, end - start);
        }
    };
}