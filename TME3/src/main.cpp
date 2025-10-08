#include <iostream>
#include <fstream>
#include <regex>
#include <chrono>
#include <string>
#include <algorithm>
#include <vector>
#include <unordered_map>
#include <ios>
#include "HashMap.h"
#include "FileUtils.h"
#include <thread>
#include<atomic>
#include<mutex>

using namespace std;

int main(int argc, char **argv)
{
        using namespace std::chrono;

        // Allow filename as optional first argument, default to project-root/WarAndPeace.txt
        // Optional second argument is mode (e.g. "freqstd" or "freq").
        // Optional third argument is num_threads (default 4).
        string filename = "../WarAndPeace.txt";
        string mode = "mt_hashes";
        int num_threads=4;
        if (argc > 1)
                filename = argv[1];
        if (argc > 2)
                mode = argv[2];

        // Check if file is readable
        ifstream check(filename, std::ios::binary);
        if (!check.is_open())
        {
                cerr << "Could not open '" << filename << "'. Please provide a readable text file as the first argument." << endl;
                cerr << "Usage: " << (argc > 0 ? argv[0] : "TME3") << " [path/to/textfile] [mode] [num threads]" << endl;
                return 2;
        }
        check.seekg(0, std::ios::end);
        std::streamoff file_size = check.tellg();
        check.close();

        cout << "Preparing to parse " << filename << " (mode=" << mode << " N=" << num_threads << "), containing " << file_size << " bytes" << endl;

        auto start = steady_clock::now();

        std::vector<std::pair<std::string, int>> pairs;

        if (mode == "freqstd") {
                ifstream input(filename, std::ios::binary);
                size_t total_words = 0;
                size_t unique_words = 0;
                std::unordered_map<std::string, int> um;
                std::string word;
                while (input >> word) { // le >> sur le ifstream coupe sur les espaces
                        word = pr::cleanWord(word);
                        if (!word.empty()) {
                                total_words++;
                                ++um[word];
                        }
                }
                unique_words = um.size();
                pairs.reserve(unique_words);
                for (const auto& p : um) pairs.emplace_back(p);
                pr::printResults(total_words, unique_words, pairs, mode + ".freq");

        } else if (mode == "freqstdf") {
                size_t total_words = 0;
                size_t unique_words = 0;
                std::unordered_map<std::string, int> um;
                pr::processRange(filename, 0, file_size, [&](const std::string& word) {
                        total_words++;
                        um[word]++;
                });
                unique_words = um.size();
                pairs.reserve(unique_words);
                for (const auto& p : um) pairs.emplace_back(p);
                pr::printResults(total_words, unique_words, pairs, mode + ".freq");

        } else if (mode == "freq") {
                size_t total_words = 0;
                size_t unique_words = 0;
                HashMap<std::string, int> hm;
                pr::processRange(filename, 0, file_size, [&](const std::string& word) {
                        total_words++;
                        hm.incrementFrequency(word);
                });
                pairs = hm.toKeyValuePairs();
                unique_words = pairs.size();
                pr::printResults(total_words, unique_words, pairs, mode + ".freq");

        } else if (mode == "partition"){
                size_t total_words = 0;
                size_t unique_words = 0;
                std::unordered_map<std::string, int> um;
                std::vector<std::streamoff> parti = pr::partition(filename,file_size,num_threads);

                for (int i=0; i<parti.size()-1; i++){
                        pr::processRange(filename, parti[i], parti[i+1], [&](const std::string& word) {
                                total_words++;
                                um[word]++;
                        });
                }
                unique_words = um.size();
                pairs.reserve(unique_words);
                for (const auto& p : um) pairs.emplace_back(p);
                pr::printResults(total_words, unique_words, pairs, mode + ".freq");

        }else if(mode ==  "mt_naive"){
                size_t total_words = 0;
                size_t unique_words = 0;
                std::unordered_map<std::string, int> um;
                std::vector<std::streamoff> parti = pr::partition(filename,file_size,num_threads);
                std::vector<thread> threads;
                threads.reserve(num_threads);
                
                for (int i=0; i<num_threads; i++){
                        threads.emplace_back([&,i](){
                                pr::processRange(filename, parti[i], parti[i+1], [&](const std::string& word) {
                                total_words++;
                                um[word]++;
                                });
                        });    
                }

                /**for (auto& t : threads){
                        t.join();
                }**/
                unique_words = um.size();
                pairs.reserve(unique_words);
                for (const auto& p : um) pairs.emplace_back(p);
                pr::printResults(total_words, unique_words, pairs, mode + ".freq");

        }else if(mode ==  "mt_atomic"){
                std::atomic<size_t> total_words = 0;
                size_t unique_words = 0;
                std::unordered_map<std::string, int> um;
                std::vector<std::streamoff> parti = pr::partition(filename,file_size,num_threads);
                std::vector<thread> threads;
                threads.reserve(num_threads);
                
                for (int i=0; i<num_threads; i++){
                        threads.emplace_back([&,i](){
                                pr::processRange(filename, parti[i], parti[i+1], [&](const std::string& word) {
                                total_words++;
                                um[word]++;
                                });
                        });    
                }

                for (auto& t : threads){
                        t.join();
                }
                unique_words = um.size();
                pairs.reserve(unique_words);
                for (const auto& p : um) pairs.emplace_back(p);
                pr::printResults(total_words, unique_words, pairs, mode + ".freq");
        }else if(mode ==  "mt_mutex"){
                std::mutex m;
                size_t total_words = 0;
                size_t unique_words = 0;
                std::unordered_map<std::string, int> um;
                std::vector<std::streamoff> parti = pr::partition(filename,file_size,num_threads);
                std::vector<thread> threads;
                threads.reserve(num_threads);
                
                for (int i=0; i<num_threads; i++){
                        threads.emplace_back([&,i](){
                                pr::processRange(filename, parti[i], parti[i+1], [&](const std::string& word) {
                                        m.lock();
                                        total_words++;
                                        um[word]++;
                                        m.unlock();
                                });
                        });    
                }

                for (auto& t : threads){
                        t.join();
                }
                unique_words = um.size();
                pairs.reserve(unique_words);
                for (const auto& p : um) pairs.emplace_back(p);
                pr::printResults(total_words, unique_words, pairs, mode + ".freq");
        }else if(mode ==  "mt_hashes"){
                vector<unordered_map<string,int>> hashes(num_threads);
                std::atomic<size_t> total_words = 0;
                size_t unique_words = 0;
                std::unordered_map<std::string, int> um;
                std::vector<std::streamoff> parti = pr::partition(filename,file_size,num_threads);
                std::vector<thread> threads;
                threads.reserve(num_threads);
                
                
                for (int i=0; i<num_threads; i++){
                        threads.emplace_back([&,i](){
                                pr::processRange(filename, parti[i], parti[i+1], [&](const std::string& word) {
                                        total_words++;
                                        ++hashes[i][word];
                                });
                        });    
                }

                
                for (auto& t : threads){
                        t.join();
                }
                        
                for (auto &h: hashes){
                        // On itere sur h et on affecte ou on somme les fréquences
                        for (const auto& [key, value] : h) {
                                um[key] += value;
                        }      
                }
                unique_words = um.size();
                pairs.reserve(unique_words);
                for (const auto& p : um) pairs.emplace_back(p);
                pr::printResults(total_words, unique_words, pairs, mode + ".freq");
                
        }else {
                cerr << "Unknown mode '" << mode << "'. Supported modes: freqstd, freq, freqstdf" << endl;
                return 1;
        }

        // print a single total runtime for successful runs
        auto end = steady_clock::now();
        cout << "Total runtime (wall clock) : " << duration_cast<milliseconds>(end - start).count() << " ms" << endl;

        return 0;
}

