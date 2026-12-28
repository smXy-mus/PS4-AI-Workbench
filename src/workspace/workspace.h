#pragma once

#include <cstddef>
#include <filesystem>
#include <string>
#include <vector>

namespace workbench {

struct FileEntry {
    std::string path;
    bool directory = false;
    std::uintmax_t size = 0;
};

struct SearchMatch {
    std::string path;
    std::size_t line = 0;
    std::string text;
};

enum class ProposalKind {
    Create,
    Update,
    Delete
};

// A proposal is inert data. This class never applies model-generated changes.
struct FileProposal {
    ProposalKind kind;
    std::string path;
    std::string content;
    std::string reason;
};

class Workspace {
public:
    explicit Workspace(const std::filesystem::path& root);

    const std::filesystem::path& root() const noexcept;

    std::vector<FileEntry> list_files(
        const std::string& directory = "",
        bool recursive = false,
        std::size_t max_entries = 200,
        std::size_t max_depth = 8) const;

    std::string read_text_file(
        const std::string& path,
        std::size_t max_bytes = 65536) const;

    std::vector<SearchMatch> search_text(
        const std::string& query,
        const std::string& directory = "",
        const std::string& extension = "",
        std::size_t max_matches = 100,
        std::size_t max_file_bytes = 262144) const;

    FileProposal propose_create(
        const std::string& path,
        const std::string& content,
        const std::string& reason) const;

    FileProposal propose_update(
        const std::string& path,
        const std::string& content,
        const std::string& reason,
        std::size_t max_original_bytes = 262144) const;

    FileProposal propose_delete(
        const std::string& path,
        const std::string& reason) const;

private:
    std::filesystem::path root_;

    std::filesystem::path resolve_existing(const std::string& relative) const;
    std::filesystem::path resolve_new_file(const std::string& relative) const;
    bool is_within_root(const std::filesystem::path& candidate) const;
    static void validate_relative_path(const std::string& relative, bool allow_empty);
    static bool looks_like_text(const std::string& content);
};

} // namespace workbench
