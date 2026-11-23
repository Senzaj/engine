#pragma once

#include "model.h"
#include <assimp/Importer.hpp>
#include <memory>

class ModelFolder
{
public:
    explicit ModelFolder(std::filesystem::path directory);
    void refresh();
    std::unique_ptr<Model> current;

private:
    struct FileInfo
    {
        std::filesystem::file_time_type modified;
        std::uintmax_t size;
        bool operator==(const FileInfo&) const = default;
    };
    using FileList = std::map<std::filesystem::path, FileInfo>;
    bool scanFiles(FileList& result) const;
    std::filesystem::path directory, selected;
    FileList files;
    Assimp::Importer formats;
    bool scanned = false;
};
