/**
 * @file File_reader.hpp
 * @brief Native file-picker integration and multi-format sequence loader.
 *
 * Launches the OS file dialog (Windows PowerShell on native Windows or WSL,
 * zenity/kdialog on native Linux), extracts text from plain-text, CSV/TSV,
 * DOCX, or PDF files, tokenizes the sequence, and infers the most general
 * DataType (int -> double -> string) across all tokens.
 */
#pragma once
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <array>
#include <filesystem>
#include "ValueUtils.hpp"

/**
 * @brief Result returned by FileReader::loadRawTokens().
 */
struct RawSequenceResult {
    bool success = false;
    std::vector<std::string> tokens;
    DataType detectedType = DataType::Int;
    std::string filePath;
    std::string message;
};

/**
 * @brief Stateless utility class for picking files and loading tokenized sequences.
 */
class FileReader {
private:
    /** @brief Executes a shell command via popen and returns trimmed stdout. */
    static std::string runShellCapture(const std::string& cmd) {
        std::string output;
#ifdef _WIN32
        FILE* pipe = _popen(cmd.c_str(), "r");
#else
        FILE* pipe = popen(cmd.c_str(), "r");
#endif
        if (!pipe) return "";
        std::array<char, 512> buffer{};
        while (fgets(buffer.data(), static_cast<int>(buffer.size()), pipe) != nullptr) {
            output += buffer.data();
        }
#ifdef _WIN32
        _pclose(pipe);
#else
        pclose(pipe);
#endif
        while (!output.empty() && (output.back() == '\n' || output.back() == '\r' || output.back() == ' ')) {
            output.pop_back();
        }
        return output;
    }

    static std::string toLower(std::string s) {
        for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        return s;
    }

    /** @brief Escapes single quotes for safe embedding inside POSIX single-quoted strings. */
    static std::string escapeSingleQuotesShell(const std::string& s) {
        std::string out;
        for (char c : s) {
            if (c == '\'') out += "'\\''";
            else out += c;
        }
        return out;
    }

    /**
     * @brief Extracts plain text from a file based on its extension.
     *
     * Supports .docx (via python3 zipfile + XML), .pdf (via pdftotext or python3
     * stream decompression fallback), and plain-text formats with a binary check.
     */
    static bool extractTextFromFile(const std::string& path, std::string& outText, std::string& outErr) {
        std::string ext = toLower(std::filesystem::path(path).extension().string());

        if (ext == ".docx") {
            // A .docx file is a ZIP archive containing word/document.xml; extract text via python3.
            std::string esc = escapeSingleQuotesShell(path);
            std::string pyCmd =
                "python3 -c \"import zipfile, xml.etree.ElementTree as ET, sys; "
                "z=zipfile.ZipFile(sys.argv[1]); "
                "root=ET.fromstring(z.read('word/document.xml')); "
                "print(' '.join(t.text for t in root.iter() if t.text))\" '" + esc + "' 2>/dev/null";
            outText = runShellCapture(pyCmd);
            if (outText.empty()) {
                outErr = "No se pudo extraer texto del archivo Word (.docx).";
                return false;
            }
            return true;
        }

        if (ext == ".pdf") {
            // Prefer pdftotext when installed; otherwise fall back to python3 zlib/regex stream extraction.
            std::string esc = escapeSingleQuotesShell(path);
            std::string cmd =
                "if command -v pdftotext >/dev/null 2>&1; then pdftotext '" + esc + "' - 2>/dev/null; "
                "else python3 -c \"import re, zlib, sys; data=open(sys.argv[1],'rb').read(); "
                "texts=[]; "
                "for m in re.finditer(rb'stream\\r?\\n(.*?)\\r?\\nendstream', data, re.S): "
                "  raw=m.group(1); "
                "  try: raw=zlib.decompress(raw)\n  except: pass\n"
                "  for t in re.findall(rb'\\(([^()]{1,200})\\)\\s*Tj', raw): texts.append(t.decode('latin1','ignore'))\n"
                "  for arr in re.findall(rb'\\[(.*?)\\]\\s*TJ', raw, re.S): "
                "    for t in re.findall(rb'\\(([^()]{1,200})\\)', arr): texts.append(t.decode('latin1','ignore'))\n"
                "print(' '.join(texts))\" '" + esc + "' 2>/dev/null; fi";
            outText = runShellCapture(cmd);
            if (outText.empty()) {
                outErr = "No se pudo leer texto del PDF (puede estar escaneado o cifrado).";
                return false;
            }
            return true;
        }

        // Plain-text files (.txt, .csv, .tsv, .dat, etc.).
        std::ifstream file(path, std::ios::binary);
        if (!file.is_open()) {
            outErr = "No se pudo abrir: " + path;
            return false;
        }
        std::ostringstream ss;
        ss << file.rdbuf();
        outText = ss.str();

        // Reject unrecognized binary files (e.g. executables or images) if >10% of the first 512 bytes are control chars.
        size_t nonPrintable = 0;
        size_t checkLen = std::min(outText.size(), static_cast<size_t>(512));
        for (size_t i = 0; i < checkLen; ++i) {
            unsigned char ch = static_cast<unsigned char>(outText[i]);
            if (ch == 0 || (ch < 9) || (ch > 13 && ch < 32)) nonPrintable++;
        }
        if (checkLen > 0 && nonPrintable * 10 > checkLen) {
            outErr = "Formato binario no soportado (" + ext + "). Usa TXT, CSV, DOCX o PDF con texto.";
            return false;
        }
        return true;
    }

public:
    /**
     * @brief Opens the native OS file chooser and returns the selected path (or empty if cancelled).
     *
     * On Windows and WSL, writes a temporary PowerShell script and invokes it in
     * STA mode (required by WinForms OpenFileDialog). On WSL the returned Windows
     * path is converted back to a POSIX path via wslpath -u. On native Linux,
     * falls back to zenity or kdialog.
     */
    static std::string openNativeFileDialog() {
        const char* psScript =
            "Add-Type -AssemblyName System.Windows.Forms\n"
            "$owner = New-Object System.Windows.Forms.Form\n"
            "$owner.TopMost = $true\n"
            "$owner.StartPosition = [System.Windows.Forms.FormStartPosition]::CenterScreen\n"
            "$f = New-Object System.Windows.Forms.OpenFileDialog\n"
            "$f.Title = 'Seleccionar archivo de secuencia'\n"
            "$f.Filter = 'Datos (*.txt;*.csv;*.tsv;*.docx;*.pdf)|*.txt;*.csv;*.tsv;*.docx;*.pdf|Todos (*.*)|*.*'\n"
            "if ($f.ShowDialog($owner) -eq [System.Windows.Forms.DialogResult]::OK) {\n"
            "    Write-Output $f.FileName\n"
            "}\n"
            "$owner.Dispose()\n";

#ifdef _WIN32
        std::filesystem::path tmpPs1 = std::filesystem::temp_directory_path() / "ds_visualizer_dialog.ps1";
        {
            std::ofstream out(tmpPs1, std::ios::binary);
            out << psScript;
        }
        std::string cmd = "powershell -NoProfile -STA -ExecutionPolicy Bypass -File \"" + tmpPs1.string() + "\"";
        std::string res = runShellCapture(cmd);
        std::error_code ec;
        std::filesystem::remove(tmpPs1, ec);
        return res;
#else
        // On WSL, write a temporary .ps1 script instead of passing inline code to avoid
        // POSIX shell expansion of PowerShell '$' variables and quoting conflicts, then
        // run powershell.exe and translate the chosen Windows path with wslpath -u.
        std::string hasPs = runShellCapture("command -v powershell.exe 2>/dev/null");
        if (!hasPs.empty()) {
            const std::string tmpPs1 = "/tmp/ds_visualizer_dialog.ps1";
            {
                std::ofstream out(tmpPs1, std::ios::binary);
                out << psScript;
            }
            std::string winPs1 = runShellCapture("wslpath -w '" + tmpPs1 + "' 2>/dev/null");
            std::string winSelected = runShellCapture(
                "powershell.exe -NoProfile -STA -ExecutionPolicy Bypass -File '" + winPs1 + "' 2>/dev/null | tr -d '\\r'"
            );
            std::error_code ec;
            std::filesystem::remove(tmpPs1, ec);
            if (winSelected.empty()) return "";
            std::string escWin = escapeSingleQuotesShell(winSelected);
            return runShellCapture("wslpath -u '" + escWin + "' 2>/dev/null");
        }

        // Fallback for native Linux desktops (non-WSL).
        std::string cmd =
            "if command -v zenity >/dev/null 2>&1; then "
            "  zenity --file-selection --title='Seleccionar archivo de secuencia' 2>/dev/null; "
            "elif command -v kdialog >/dev/null 2>&1; then "
            "  kdialog --getopenfilename . 2>/dev/null; "
            "fi";
        return runShellCapture(cmd);
#endif
    }

    /**
     * @brief Reads a file, splits its contents into tokens, and detects the promoted DataType.
     *
     * Searches the given path as well as one and two parent directories up so relative
     * sample paths work from build subdirectories. Splits tokens on ',', ';', whitespace,
     * and '|', strips surrounding CSV quotes and UTF-8 BOM, and promotes the detected type
     * across all tokens (int -> double -> string).
     */
    static RawSequenceResult loadRawTokens(const std::string& filename) {
        RawSequenceResult res;
        if (filename.empty()) {
            res.message = "Seleccion cancelada.";
            return res;
        }

        std::vector<std::string> candidates = {
            filename,
            "../" + filename,
            "../../" + filename
        };

        std::string resolvedPath;
        for (const auto& p : candidates) {
            std::error_code ec;
            if (std::filesystem::exists(p, ec) && std::filesystem::is_regular_file(p, ec)) {
                resolvedPath = p;
                break;
            }
        }
        if (resolvedPath.empty()) {
            res.message = "Archivo no encontrado: " + filename;
            return res;
        }

        std::string rawText;
        std::string err;
        if (!extractTextFromFile(resolvedPath, rawText, err)) {
            res.message = err;
            return res;
        }

        // Strip UTF-8 BOM (EF BB BF) if present so the first token parses cleanly.
        if (rawText.size() >= 3 &&
            static_cast<unsigned char>(rawText[0]) == 0xEF &&
            static_cast<unsigned char>(rawText[1]) == 0xBB &&
            static_cast<unsigned char>(rawText[2]) == 0xBF) {
            rawText.erase(0, 3);
        }

        // Split on supported delimiters: comma, semicolon, whitespace, and pipe.
        std::string current;
        auto flushToken = [&]() {
            // Strip surrounding CSV/TSV quotes if present.
            while (!current.empty() && (current.front() == '"' || current.front() == '\'')) current.erase(current.begin());
            while (!current.empty() && (current.back() == '"' || current.back() == '\'')) current.pop_back();
            if (!current.empty()) {
                res.tokens.push_back(current);
                current.clear();
            }
        };

        for (char c : rawText) {
            if (c == ',' || c == ';' || c == '\n' || c == '\r' || c == '\t' || c == ' ' || c == '|') {
                flushToken();
            } else {
                current.push_back(c);
            }
        }
        flushToken();

        if (res.tokens.empty()) {
            res.message = "El archivo no contiene datos validos separados por ',', ';' o espacios.";
            return res;
        }

        // Infer the narrowest DataType that can represent every token (int -> double -> string).
        DataType dtype = DataType::Int;
        for (const auto& tok : res.tokens) {
            dtype = promoteType(dtype, detectTokenType(tok));
        }

        res.success = true;
        res.detectedType = dtype;
        res.filePath = resolvedPath;
        res.message = "Cargados " + std::to_string(res.tokens.size()) + " datos (tipo: " +
                      std::string(dataTypeName(dtype)) + ") de " +
                      std::filesystem::path(resolvedPath).filename().string();
        return res;
    }
};
