//
// Created by ash on 2/10/26.
//

#include <fstream>
#include <iostream>
#include <thread>
#include <filesystem>

// #include <opus/opus.h>

#include "SampleFile.h"
#include "SPXReader.h"

namespace fs = std::filesystem;

int processSPX(const fs::path& path, const fs::path& dest) {
    std::cout << "Unpacking SPX at " << path << " to " << dest << std::endl;

    std::ifstream ifs;
    ifs.open(path, std::ios::in | std::ios::binary);

    if (!ifs.is_open()) {
        std::cerr << "Failed to open input file!" << std::endl;
        return 1;
    }

    auto *rdr = new SPXReader(&ifs);

    std::ofstream ofs;

    auto mf = rdr->getManifest();
    if (mf != nullptr) {
        ofs.open(dest / "manifest.xml", std::ios::out | std::ios::binary);
        ofs.write(mf->data(), mf->size());
        ofs.close();

        std::cout << " Extracted \"manifest.xml\" -> " << dest / "manifest.xml" << std::endl;
    }

    auto drm = rdr->getDrumSet();
    if (drm != nullptr) {
        ofs.open(dest / "drum.drm", std::ios::out | std::ios::binary);
        ofs.write(drm->data(), drm->size());
        ofs.close();

        std::cout << " Extracted \"drum.drm\" -> " << dest / "drum.drm" << std::endl;
    }

    auto img = rdr->getImage();
    if (img != nullptr) {
        ofs.open(dest / "image.png", std::ios::out | std::ios::binary);
        ofs.write(img->data(), img->size());
        ofs.close();

        std::cout << " Extracted \"image.png\" -> " << dest / "image.png" << std::endl;
    }

    for (const auto & [name, data] : rdr->getEntries()) {

        auto cleanedName = std::string(name);
        for (char & i : cleanedName) {
            if (i == '\\') i = '/';
        }
        create_directories((dest / cleanedName).parent_path());
        ofs.open(dest / cleanedName, std::ios::out | std::ios::binary);
        if (data != nullptr) {
            ofs.write(data->data(), data->size());
        }
        ofs.close();

        std::cout << " Extracted \"" << name << "\" -> " << dest / cleanedName << std::endl;
    }

    delete rdr;

    return 0;
}

int processSTS(const fs::path& path, const fs::path& dest) {
    std::cout << "Unpacking STS at " << path << " to " << dest << std::endl;

    std::ifstream ifs;
    ifs.open(path, std::ios::in | std::ios::binary);

    if (!ifs.is_open()) {
        std::cerr << "Failed to open input file!" << std::endl;
        return 1;
    }

    auto *rdr = new SampleFile(&ifs);

    std::ofstream ofs;

    for (const auto & entry : rdr->entries()) {
        fs::path outPath = dest / "SFZ" / entry.name;
        ofs.open(outPath, std::ios::out | std::ios::binary);
        ofs.write((char*) rdr->getEntry(entry), entry.endPos - entry.startPos);
        ofs.close();

        std::cout << " Extracted " << "\"" << entry.name << "\"" << " -> " << outPath << std::endl;
    }

    delete rdr;

    return 0;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        std::cerr << "Incorrect usage! " << argv[0] << " <file.spx|file.sts|directory>" << std::endl;
        return 1;
    }

    std::string inPath = argv[1];

    fs::path spxPath;
    fs::path stsPath;
    fs::path basePath;

    if (inPath.rfind(".spx") == inPath.size() - 4) {
        spxPath = fs::path(inPath);
        basePath = spxPath.parent_path();

        if (!exists(basePath / "SFZ")) {
            std::cerr << "Unable to find SFZ path!" << std::endl;
            return 1;
        }

        fs::directory_iterator iter(basePath / "SFZ");
        for (const auto &f : iter) {
            if (f.path().extension() == std::string(".sts")) {
                stsPath = f.path();
                break;
            }
        }

        if (stsPath.empty()) {
            std::cerr << "Unable to find STS file!" << std::endl;
            return 1;
        }
    } else if (inPath.rfind(".sts") == inPath.size() - 4) {
        stsPath = fs::path(inPath);
        basePath = stsPath.parent_path().parent_path();

        fs::directory_iterator iter(basePath);
        for (const auto &f : iter) {
            if (f.path().extension() == std::string(".spx")) {
                spxPath = f.path();
                break;
            }
        }

        if (spxPath.empty()) {
            std::cerr << "Unable to find SPX file!" << std::endl;
            return 1;
        }
    } else if (fs::is_directory(inPath)) {
        basePath = fs::path(inPath);

        if (!exists(basePath / "SFZ")) {
            std::cerr << "Unable to find SFZ path!" << std::endl;
            return 1;
        }

        fs::directory_iterator iter(basePath / "SFZ");
        for (const auto &f : iter) {
            if (f.path().extension() == std::string(".sts")) {
                stsPath = f.path();
                break;
            }
        }

        if (stsPath.empty()) {
            std::cerr << "Unable to find STS file!" << std::endl;
            return 1;
        }

        fs::directory_iterator iter2(basePath);
        for (const auto &f : iter2) {
            if (f.path().extension() == std::string(".spx")) {
                spxPath = f.path();
                break;
            }
        }

        if (spxPath.empty()) {
            std::cerr << "Unable to find SPX file!" << std::endl;
            return 1;
        }
    } else {
        std::cerr << "Unknown file type!" << std::endl;
        return 1;
    }

    if (!exists(spxPath) || spxPath.empty() || !exists(stsPath) || stsPath.empty()) {
        std::cerr << "Could not resolve all required files!" << std::endl;
        return 1;
    }

    auto pathEnd = --basePath.end();
    while (pathEnd->empty() && pathEnd != basePath.begin()) {
        --pathEnd;
    }

    std::string name;;

    if (pathEnd->empty()) {
        name = std::string("spx_out");
    } else {
        name = pathEnd->string();
    }

    auto outPath = fs::current_path() / name;
    create_directories(outPath);

    int res;
    if (res = processSPX(spxPath, outPath); res != 0)
        return res;

    if (res = processSTS(stsPath, outPath); res != 0)
        return res;

    std::cout << "Done!" << std::endl;

    return 0;
}
