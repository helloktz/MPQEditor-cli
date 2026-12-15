// SPDX-License-Identifier: MIT
#include <StormLib.h>
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>

namespace fs = std::filesystem;

namespace {
constexpr char help[] = R"(MPQEditor-cli - Windows MPQ archive tool
  MPQEditor-cli.exe list ARCHIVE [MASK]
  MPQEditor-cli.exe extract ARCHIVE MEMBER OUTPUT
  MPQEditor-cli.exe create ARCHIVE
  MPQEditor-cli.exe add ARCHIVE MEMBER INPUT
  MPQEditor-cli.exe replace ARCHIVE MEMBER INPUT
  MPQEditor-cli.exe rename ARCHIVE MEMBER NEW_MEMBER
  MPQEditor-cli.exe remove ARCHIVE MEMBER
  MPQEditor-cli.exe --version

MEMBER is the internal MPQ path. Use a quoted mask such as "*.dbc".
Create and extract never overwrite files. Edits replace the archive on success.
)";

void check(bool success, const char* action)
{
    if (!success)
    {
        const auto code = SErrGetLastError();
        throw std::runtime_error(std::string(action) + " failed (StormLib error " + std::to_string(code) + ")");
    }
}

struct Archive
{
    HANDLE handle = nullptr;
    Archive(const fs::path& path, bool create, bool writable)
    {
        if (create)
            check(SFileCreateArchive(path.c_str(), MPQ_CREATE_LISTFILE | MPQ_CREATE_ARCHIVE_V1, 4096, &handle),
                  "Create archive");
        else
            check(SFileOpenArchive(path.c_str(), 0, writable ? 0 : MPQ_OPEN_READ_ONLY, &handle), "Open archive");
    }
    Archive(const Archive&) = delete;
    Archive& operator=(const Archive&) = delete;
    ~Archive() { if (handle) SFileCloseArchive(handle); }
    void finish()
    {
        check(SFileFlushArchive(handle), "Flush archive");
        check(SFileCloseArchive(std::exchange(handle, nullptr)), "Close archive");
    }
};

// Keep intermediate files on the same volume as the destination.
struct Staging
{
    fs::path dir;
    fs::path file;
    explicit Staging(const fs::path& destination)
        : dir(destination.parent_path() / (L".mpq-tmp-" + std::to_wstring(GetCurrentProcessId()))),
          file(dir / L"payload")
    {
        if (!fs::create_directory(dir))
            throw std::runtime_error("Temporary directory already exists");
    }
    Staging(const Staging&) = delete;
    Staging& operator=(const Staging&) = delete;
    ~Staging()
    {
        std::error_code ignored;
        fs::remove(file, ignored);
        fs::remove(dir, ignored);
    }
    void publish(const fs::path& destination, bool replace)
    {
        if (!MoveFileExW(file.c_str(), destination.c_str(), replace ? MOVEFILE_REPLACE_EXISTING : 0))
            throw std::system_error(GetLastError(), std::system_category(), "Commit output");
    }
};

std::string member(const wchar_t* value)
{
    auto text = fs::path(value).u8string();
    std::replace(text.begin(), text.end(), '/', '\\');
    if (text.empty())
        throw std::runtime_error("Empty member name");
    return text;
}

void list(HANDLE archive, const std::string& mask)
{
    SFILE_FIND_DATA entry{};
    HANDLE search = SFileFindFirstFile(archive, mask.c_str(), &entry, nullptr);
    if (!search)
    {
        check(SErrGetLastError() == ERROR_NO_MORE_FILES, "List entries");
        return;
    }
    do
    {
        std::cout << entry.cFileName << '\n';
    } while (SFileFindNextFile(search, &entry));
    const auto code = SErrGetLastError();
    SFileFindClose(search);
    if (code != ERROR_NO_MORE_FILES)
        throw std::runtime_error("Enumeration failed: " + std::to_string(code));
}

void edit(HANDLE archive, const std::wstring& cmd, const std::string& name, const wchar_t* arg)
{
    if (cmd == L"remove")
        check(SFileRemoveFile(archive, name.c_str(), SFILE_OPEN_FROM_MPQ), "Remove member");
    else if (cmd == L"rename")
        check(SFileRenameFile(archive, name.c_str(), member(arg).c_str()), "Rename member");
    else
    {
        const bool replace = cmd == L"replace";
        if (replace && !SFileHasFile(archive, name.c_str()))
            throw std::runtime_error("Member does not exist");
        const DWORD flags = MPQ_FILE_COMPRESS | (replace ? MPQ_FILE_REPLACEEXISTING : 0);
        check(SFileAddFileEx(archive, arg, name.c_str(), flags, MPQ_COMPRESSION_ZLIB,
                             MPQ_COMPRESSION_ZLIB), "Write member");
    }
}
} // namespace

int wmain(int argc, wchar_t** argv)
try
{
    const std::wstring cmd = argc > 1 ? argv[1] : L"";
    if (cmd == L"--version")
    {
        std::cout << "MPQEditor-cli " APP_VERSION "\n";
        return 0;
    }
    if (cmd == L"--help" || cmd == L"-h" || argc == 1)
    {
        std::cout << help;
        return 0;
    }
    const bool create = cmd == L"create";
    const bool valid = (create && argc == 3) || (cmd == L"list" && (argc == 3 || argc == 4))
        || (cmd == L"remove" && argc == 4)
        || ((cmd == L"extract" || cmd == L"add" || cmd == L"replace" || cmd == L"rename") && argc == 5);
    if (!valid)
    {
        std::cerr << help;
        return 2;
    }

    const fs::path path = fs::absolute(argv[2]);
    if (cmd == L"list" || cmd == L"extract")
    {
        Archive archive(path, false, false);
        if (cmd == L"list")
            list(archive.handle, argc == 4 ? member(argv[3]) : "*");
        else
        {
            const auto output = fs::absolute(argv[4]);
            if (fs::exists(output))
                throw std::runtime_error("Output already exists");
            Staging temp(output);
            check(SFileExtractFile(archive.handle, member(argv[3]).c_str(), temp.file.c_str(),
                                   SFILE_OPEN_FROM_MPQ), "Extract member");
            temp.publish(output, false);
        }
        return 0;
    }

    if (create && fs::exists(path))
        throw std::runtime_error("Archive already exists");
    Staging temp(path);
    if (!create)
        fs::copy_file(path, temp.file);
    Archive archive(temp.file, create, true);
    if (!create)
        edit(archive.handle, cmd, member(argv[3]), argv[4]);
    archive.finish();
    temp.publish(path, !create);
    return 0;
}
catch (const std::exception& e)
{
    std::cerr << "MPQEditor-cli: " << e.what() << '\n';
    return 1;
}
