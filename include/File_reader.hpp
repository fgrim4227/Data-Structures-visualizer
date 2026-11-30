#pragma once
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>

template <typename T>
struct SequenceReadResult {
    bool success = false;
    std::vector<T> values;
    std::string message;
};

template <typename T>
class FileReader {
public:
    static SequenceReadResult<T> loadSequence(const std::string& filename) {
        SequenceReadResult<T> result;
        std::vector<std::string> candidatePaths = {
            filename,
            "../" + filename,
            "../../" + filename
        };

        std::ifstream file;
        std::string openedPath;
        for (const auto& path : candidatePaths) {
            file.open(path);
            if (file.is_open()) {
                openedPath = path;
                break;
            }
            file.clear();
        }

        if (!file.is_open()) {
            result.success = false;
            result.message = "No se encontro: " + filename;
            return result;
        }

        std::string line, item;
        while (std::getline(file, line)) {
            for (char& c : line) {
                if (c == ';' || c == '\t' || c == '\r' || c == '\n' || c == ' ') {
                    c = ',';
                }
            }
            std::stringstream ss(line);
            while (std::getline(ss, item, ',')) {
                item.erase(std::remove_if(item.begin(), item.end(), [](unsigned char ch) {
                    return std::isspace(ch);
                }), item.end());

                if (!item.empty()) {
                    try {
                        result.values.push_back(static_cast<T>(std::stoi(item)));
                    } catch (...) {
                        // Ignorar tokens no numéricos
                    }
                }
            }
        }

        result.success = !result.values.empty();
        if (result.success) {
            result.message = "Cargados " + std::to_string(result.values.size()) + " valores (" + openedPath + ")";
        } else {
            result.message = "Archivo vacio o sin numeros validos";
        }
        return result;
    }
};
