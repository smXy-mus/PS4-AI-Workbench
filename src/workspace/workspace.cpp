#include "workspace.h"

#include <algorithm>
#include <fstream>
#include <iterator>
#include <stdexcept>

namespace workbench {
namespace fs = std::filesystem;

Workspace::Workspace(const fs::path& root) {
    std::error_code ec;
    root_ = fs::canonical(root, ec);
    if (ec || !fs::is_directory(root_)) {
        throw std::runtime_error("workspace root must be an existing directory");
    }
}

const fs::path& Workspace::root() const noexcept {
    return root_;
}

bool Workspace::is_within_root(const fs::path& candidate) const {
    auto root_it = root_.begin();
    auto candidate_it = candidate.begin();
    for (; root_it != root_.end(); ++root_it, ++candidate_it) {
        if (candidate_it == candidate.end() || *root_it != *candidate_it) {
            return false;
        }
    }
    return true;
}

void Workspace::validate_relative_path(const std::string& relative, bool allow_empty) {
    if (relative.empty()) {
        if (allow_empty) return;
        throw std::runtime_error("empty path is not allowed");
    }

    const fs::path path(relative);
    if (path.is_absolute() || path.has_root_name() || path.has_root_directory()) {
        throw std::runtime_error("absolute paths are not allowed");
    }
    if (relative.find('\0') != std::string::npos) {
        throw std::runtime_error("NUL byte in path");
    }
    for (const auto& part : path) {
        if (part == ".." || part == ".") {
            throw std::runtime_error("dot path components are not allowed");
        }
    }
}

fs::path Workspace::resolve_existing(const std::string& relative) const {
    validate_relative_path(relative, false);
    std::error_code ec;
    const auto resolved = fs::canonical(root_ / fs::path(relative), ec);
    if (ec || !is_within_root(resolved)) {
        throw std::runtime_error("path does not exist or escapes the workspace");
    }
    return resolved;
}

fs::path Workspace::resolve_new_file(const std::string& relative) const {
    validate_relative_path(relative, false);
    const fs::path requested(relative);
    if (requested.filename().empty()) {
        throw std::runtime_error("destination must name a file");
    }
    const auto parent = requested.parent_path().empty() ? root_ : requested.parent_path();
    std::error_code ec;
    const auto resolved_parent = fs::canonical(root_ / parent, ec);
    if (ec || !is_within_root(resolved_parent) || !fs::is_directory(resolved_parent)) {
        throw std::runtime_error("destination parent is missing or outside the workspace");
    }
    const auto target = resolved_parent / requested.filename();
    if (fs::exists(target, ec) || ec) {
        throw std::runtime_error("destination already exists");
    }
    return target;
}

bool Workspace::looks_like_text(const std::string& content) {
    return content.find('\0') == std::string::npos;
}

std::vector<FileEntry> Workspace::list_files(
    const std::string& directory,
    bool recursive,
    std::size_t max_entries,
    std::size_t max_depth) const {

    validate_relative_path(directory, true);
    if (max_entries == 0) return {};

    std::error_code ec;
    const auto base = directory.empty() ? root_ : resolve_existing(directory);
    if (!fs::is_directory(base)) {
        throw std::runtime_error("requested path is not a directory");
    }

    std::vector<FileEntry> result;
    if (!recursive) {
        for (fs::directory_iterator it(base, fs::directory_options::skip_permission_denied, ec), end;
             it != end && result.size() < max_entries; it.increment(ec)) {
            if (ec) { ec.clear(); continue; }
            const auto status = it->symlink_status(ec);
            if (ec || fs::is_symlink(status)) { ec.clear(); continue; }
            const bool is_dir = fs::is_directory(status);
            const auto rel = fs::relative(it->path(), root_, ec);
            if (ec) { ec.clear(); continue; }
            const auto size = is_dir ? 0 : fs::file_size(it->path(), ec);
            if (ec) ec.clear();
            result.push_back({rel.generic_string(), is_dir, is_dir ? 0 : size});
        }
        return result;
    }

    fs::recursive_directory_iterator it(
        base, fs::directory_options::skip_permission_denied, ec), end;
    for (; it != end && result.size() < max_entries; it.increment(ec)) {
        if (ec) { ec.clear(); continue; }
        const auto depth = static_cast<std::size_t>(it.depth());
        const auto status = it->symlink_status(ec);
        if (ec) { ec.clear(); continue; }
        if (fs::is_symlink(status)) {
            if (fs::is_directory(status)) it.disable_recursion_pending();
            continue;
        }
        if (depth >= max_depth && fs::is_directory(status)) {
            it.disable_recursion_pending();
        }
        const bool is_dir = fs::is_directory(status);
        const auto rel = fs::relative(it->path(), root_, ec);
        if (ec) { ec.clear(); continue; }
        const auto size = is_dir ? 0 : fs::file_size(it->path(), ec);
        if (ec) ec.clear();
        result.push_back({rel.generic_string(), is_dir, is_dir ? 0 : size});
    }
    return result;
}

std::string Workspace::read_text_file(const std::string& path, std::size_t max_bytes) const {
    const auto resolved = resolve_existing(path);
    if (!fs::is_regular_file(resolved)) {
        throw std::runtime_error("path is not a regular file");
    }
    const auto size = fs::file_size(resolved);
    if (size > max_bytes) {
        throw std::runtime_error("file exceeds the read limit; request a smaller range");
    }

    std::ifstream input(resolved, std::ios::binary);
    if (!input) throw std::runtime_error("cannot open file");
    std::string content((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
    if (!looks_like_text(content)) {
        throw std::runtime_error("binary file rejected by text reader");
    }
    return content;
}

std::vector<SearchMatch> Workspace::search_text(
    const std::string& query,
    const std::string& directory,
    const std::string& extension,
    std::size_t max_matches,
    std::size_t max_file_bytes) const {

    if (query.empty()) throw std::runtime_error("search query must not be empty");
    validate_relative_path(directory, true);
    std::vector<SearchMatch> matches;
    if (max_matches == 0) return matches;

    const auto entries = list_files(directory, true, 1000, 12);
    for (const auto& entry : entries) {
        if (entry.directory || entry.size > max_file_bytes) continue;
        const fs::path p(entry.path);
        if (!extension.empty() && p.extension().string() != extension) continue;
        try {
            const auto content = read_text_file(entry.path, max_file_bytes);
            std::size_t line_no = 1;
            std::size_t start = 0;
            while (start <= content.size()) {
                const auto end = content.find('\n', start);
                const auto line = content.substr(start, end == std::string::npos ? std::string::npos : end - start);
                if (line.find(query) != std::string::npos) {
                    matches.push_back({entry.path, line_no, line.substr(0, 512)});
                    if (matches.size() >= max_matches) return matches;
                }
                if (end == std::string::npos) break;
                start = end + 1;
                ++line_no;
            }
        } catch (const std::exception&) {
            // Skip files that are unreadable, binary, or otherwise unsuitable for text search.
        }
    }
    return matches;
}

FileProposal Workspace::propose_create(
    const std::string& path,
    const std::string& content,
    const std::string& reason) const {
    (void)resolve_new_file(path);
    if (!looks_like_text(content)) throw std::runtime_error("binary content is not accepted");
    return {ProposalKind::Create, path, content, reason};
}

FileProposal Workspace::propose_update(
    const std::string& path,
    const std::string& content,
    const std::string& reason,
    std::size_t max_original_bytes) const {
    const auto resolved = resolve_existing(path);
    if (!fs::is_regular_file(resolved) || fs::file_size(resolved) > max_original_bytes) {
        throw std::runtime_error("target is not a supported regular file or exceeds the update limit");
    }
    (void)read_text_file(path, max_original_bytes);
    if (!looks_like_text(content)) throw std::runtime_error("binary content is not accepted");
    return {ProposalKind::Update, path, content, reason};
}

FileProposal Workspace::propose_delete(
    const std::string& path,
    const std::string& reason) const {
    const auto resolved = resolve_existing(path);
    if (!fs::is_regular_file(resolved)) {
        throw std::runtime_error("only regular files can be proposed for deletion");
    }
    return {ProposalKind::Delete, path, "", reason};
}

} // namespace workbench
