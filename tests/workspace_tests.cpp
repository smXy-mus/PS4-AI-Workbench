#include "workspace/workspace.h"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

static void write_file(const fs::path& path, const std::string& value) {
    std::ofstream out(path, std::ios::binary);
    out << value;
}

template <typename Fn>
static void must_throw(Fn fn) {
    bool thrown = false;
    try { fn(); } catch (const std::exception&) { thrown = true; }
    assert(thrown);
}

int main() {
    const auto root = fs::temp_directory_path() / "ps4-ai-workbench-test";
    fs::remove_all(root);
    fs::create_directories(root / "src");
    write_file(root / "src" / "main.cpp", "int main() { return 0; }\n");
    write_file(root / "notes.txt", "alpha\nbeta alpha\n");

    workbench::Workspace ws(root);

    const auto files = ws.list_files("", true, 100, 8);
    assert(!files.empty());

    const auto source = ws.read_text_file("src/main.cpp");
    assert(source.find("int main") != std::string::npos);

    const auto matches = ws.search_text("alpha", "", ".txt", 10);
    assert(matches.size() == 2);
    assert(matches[0].line == 1);
    assert(matches[1].line == 2);

    const auto create = ws.propose_create("src/new.cpp", "int value = 1;\n", "add a file");
    assert(create.kind == workbench::ProposalKind::Create);
    assert(!fs::exists(root / "src" / "new.cpp"));

    const auto update = ws.propose_update("notes.txt", "changed\n", "revise notes");
    assert(update.kind == workbench::ProposalKind::Update);
    assert(ws.read_text_file("notes.txt").find("alpha") != std::string::npos);

    const auto remove = ws.propose_delete("notes.txt", "remove obsolete file");
    assert(remove.kind == workbench::ProposalKind::Delete);
    assert(fs::exists(root / "notes.txt"));

    must_throw([&] { ws.read_text_file("../outside.txt"); });
    must_throw([&] { ws.propose_create("../escape.txt", "x", "escape"); });
    must_throw([&] { ws.propose_create("notes.txt", "x", "overwrite"); });

    write_file(root / "binary.bin", std::string("a\0b", 3));
    must_throw([&] { ws.read_text_file("binary.bin"); });

    fs::remove_all(root);
    std::cout << "workspace tests passed\n";
    return 0;
}
