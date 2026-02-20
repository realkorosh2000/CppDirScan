// CopyRight (C) Korosh 2026
// Used FLSL_DirScan!
#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <windows.h>
#include <conio.h>  // for _kbhit() and _getch()

const std::string OUTPUT_FILE = "Scan.txt";

// Convert wide string to UTF-8 string
std::string WideToUTF8(const std::wstring& wstr) {
    if (wstr.empty()) return std::string();
    
    int size_needed = WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), 
                                          NULL, 0, NULL, NULL);
    std::string strTo(size_needed, 0);
    WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), 
                        &strTo[0], size_needed, NULL, NULL);
    return strTo;
}

// Convert UTF-8 to wide string
std::wstring UTF8ToWide(const std::string& str) {
    if (str.empty()) return std::wstring();
    
    int size_needed = MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), NULL, 0);
    std::wstring wstrTo(size_needed, 0);
    MultiByteToWideChar(CP_UTF8, 0, &str[0], (int)str.size(), &wstrTo[0], size_needed);
    return wstrTo;
}

// Get file size
ULONG64 GetFileSizeEx(const std::wstring& path) {
    HANDLE hFile = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, NULL,
                                OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (hFile == INVALID_HANDLE_VALUE) return 0;
    
    LARGE_INTEGER size;
    if (!GetFileSizeEx(hFile, &size)) {
        CloseHandle(hFile);
        return 0;
    }
    
    CloseHandle(hFile);
    return size.QuadPart;
}

// Check if path is a directory
bool IsDirectory(const std::wstring& path) {
    DWORD attrib = GetFileAttributesW(path.c_str());
    return (attrib != INVALID_FILE_ATTRIBUTES && (attrib & FILE_ATTRIBUTE_DIRECTORY));
}

// Function to calculate directory size recursively
ULONG64 get_dir_size(const std::wstring& path) {
    ULONG64 total = 0;
    std::wstring searchPath = path + L"\\*";
    
    WIN32_FIND_DATAW findData;
    HANDLE hFind = FindFirstFileW(searchPath.c_str(), &findData);
    
    if (hFind != INVALID_HANDLE_VALUE) {
        do {
            // Skip . and ..
            if (wcscmp(findData.cFileName, L".") == 0 || wcscmp(findData.cFileName, L"..") == 0) {
                continue;
            }
            
            std::wstring fullPath = path + L"\\" + findData.cFileName;
            
            if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                // Recursively get subdirectory size
                total += get_dir_size(fullPath);
            } else {
                // Add file size
                LARGE_INTEGER fileSize;
                fileSize.HighPart = findData.nFileSizeHigh;
                fileSize.LowPart = findData.nFileSizeLow;
                total += fileSize.QuadPart;
            }
        } while (FindNextFileW(hFind, &findData) != 0);
        
        FindClose(hFind);
    }
    
    return total;
}

// Recursive scan function
void scan(const std::wstring& path, std::ofstream& out, int level = 0) {
    std::string indent(level * 4, ' ');  // 4 spaces per indent level
    
    if (level == 0) {
        out << WideToUTF8(path) << ":{" << std::endl;
    }
    
    std::wstring searchPath = path + L"\\*";
    
    WIN32_FIND_DATAW findData;
    HANDLE hFind = FindFirstFileW(searchPath.c_str(), &findData);
    
    if (hFind != INVALID_HANDLE_VALUE) {
        std::vector<std::wstring> dirs;
        std::vector<std::wstring> files;
        
        // First pass: collect directories and files separately
        do {
            // Skip . and ..
            if (wcscmp(findData.cFileName, L".") == 0 || wcscmp(findData.cFileName, L"..") == 0) {
                continue;
            }
            
            std::wstring fullPath = path + L"\\" + findData.cFileName;
            
            if (findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
                dirs.push_back(fullPath);
            } else {
                files.push_back(fullPath);
            }
        } while (FindNextFileW(hFind, &findData) != 0);
        
        FindClose(hFind);
        
        // Process directories
        for (const auto& dir : dirs) {
            ULONG64 size = get_dir_size(dir);
            std::wstring dirName = dir.substr(dir.find_last_of(L"\\") + 1);
            
            if (size == 0) {
                out << indent << WideToUTF8(dirName) << "/ [dir] None" << std::endl;
            } else {
                out << indent << WideToUTF8(dirName) << "/ [dir] " << size << " byte" << std::endl;
            }
            
            // RECURSIVE CALL
            scan(dir, out, level + 1);
        }
        
        // Process files
        for (const auto& file : files) {
            ULONG64 size = GetFileSizeEx(file);
            std::wstring fileName = file.substr(file.find_last_of(L"\\") + 1);
            out << indent << WideToUTF8(fileName) << " [File] " << size << " byte" << std::endl;
        }
    }
    
    if (level == 0) {
        out << "}" << std::endl;
    }
}

int main() {
    std::string START_PATH;
    
    std::cout << "Input a path to start scanning" << std::endl;
    std::cout << "Press ESC to scan this script directory" << std::endl;
    
    // ESC support
    if (_kbhit() && _getch() == 27) {  // 27 is ESC key
        char buffer[MAX_PATH];
        GetModuleFileNameA(NULL, buffer, MAX_PATH);
        std::string exePath(buffer);
        size_t pos = exePath.find_last_of("\\");
        if (pos != std::string::npos) {
            START_PATH = exePath.substr(0, pos);
        }
        std::cout << "ESC pressed -> scanning script directory" << std::endl;
    } else {
        std::getline(std::cin, START_PATH);
    }
    
    // Remove quotes if path is quoted
    if (START_PATH.size() >= 2 && START_PATH.front() == '"' && START_PATH.back() == '"') {
        START_PATH = START_PATH.substr(1, START_PATH.size() - 2);
    }
    
    // Convert to wide string for Windows API
    std::wstring widePath = UTF8ToWide(START_PATH);
    
    // Check if path exists
    DWORD attrib = GetFileAttributesW(widePath.c_str());
    if (attrib == INVALID_FILE_ATTRIBUTES) {
        std::cout << "Error: Path does not exist" << std::endl;
        return 1;
    }
    
    std::ofstream out(OUTPUT_FILE);
    if (!out.is_open()) {
        std::cout << "Error: Could not create output file" << std::endl;
        return 1;
    }
    
    scan(widePath, out);
    out.close();
    
    std::cout << "Scan finished. Output saved to " << OUTPUT_FILE << std::endl;
    
    return 0;
}