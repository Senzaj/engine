#include "model_folder.h"
#include <algorithm>

namespace fs = std::filesystem;

ModelFolder::ModelFolder(fs::path directory) : directory(std::move(directory)) {}

// Собирает размеры и время изменения файлов во всех подпапках.
bool ModelFolder::scanFiles(FileList& result) const
{
    std::error_code error;
    fs::recursive_directory_iterator file(directory, fs::directory_options::skip_permission_denied, error);
    const fs::recursive_directory_iterator end;
    while (!error && file != end) {
        if (file->is_regular_file(error)) {
            FileInfo info;
            info.modified = file->last_write_time(error);
            if (error) return false;
            info.size = file->file_size(error);
            if (error) return false;
            result.emplace(file->path(), info);
        }
        if (error) return false;
        file.increment(error);
    }
    return !error;
}

// При изменении файлов выбирает модель, которую удалось загрузить.
void ModelFolder::refresh()
{
    FileList snapshot;
    if (!scanFiles(snapshot) || (scanned && files == snapshot)) {
        return;
    }

    struct Candidate
    {
        fs::path path;
        fs::file_time_type modified;
        bool changed;
        bool alreadySelected;
    };
    std::vector<Candidate> candidates;
    for (const auto& [path, info] : snapshot) {
        if (formats.IsExtensionSupported(path.extension().string())) {
            bool changed = !files.contains(path) || files.at(path) != info;
            candidates.push_back({path, info.modified, changed, path == selected});
        }
    }
    // Новые и изменённые файлы идут первыми: копирование может сохранить старую дату.
    std::stable_sort(candidates.begin(), candidates.end(), [](const Candidate& a, const Candidate& b) {
        if (a.changed != b.changed) return a.changed;
        if (a.alreadySelected != b.alreadySelected) return a.alreadySelected;
        return a.modified > b.modified;
    });

    files = std::move(snapshot);
    scanned = true;
    for (const Candidate& candidate : candidates) {
        const fs::path& path = candidate.path;
        auto model = std::make_unique<Model>(path);
        if (!model->loaded()) continue;
        current = std::move(model);
        selected = path;
        std::cout << "Showing " << path << std::endl;
        return;
    }
    if (current && files.count(selected)) return;
    current.reset();
    selected.clear();
    auto sample = directory.parent_path() / "resources/objects/backpack/backpack.obj";
    std::error_code error;
    if (fs::is_regular_file(sample, error)) {
        // У демонстрационного рюкзака вертикальная координата UV отсчитывается сверху.
        current = std::make_unique<Model>(sample, UvOrigin::TopLeft);
    }
    std::cout << "Drop a model into " << directory << std::endl;
}
