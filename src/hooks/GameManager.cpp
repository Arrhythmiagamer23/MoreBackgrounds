#include <Geode/Geode.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/CCTextureCache.hpp>

using namespace geode::prelude;

static int s_requestedBgID = 1;
static int s_requestedGroundID = 1;
static int s_requestedMgID = 1;
static int s_requestedFontID = 1;

static constexpr int MAX_BG_ID = 191;     // Was 191 (Vanilla 2.2091 is 59)
static constexpr int MAX_GROUND_ID = 42; // Was 42  (Vanilla 2.2091 is 22)
static constexpr int MAX_MG_ID = 6;      // Was 6   (Vanilla 2.2091 is 3)
static constexpr int MAX_FONT_ID = 72;   // Was 72  (Vanilla 2.2091 is 60)

static std::optional<int> parseAssetID(std::string_view str, std::string_view prefix, std::string_view suffix, size_t expectedLen) {
    if (str.size() != expectedLen || !str.starts_with(prefix) || !str.ends_with(suffix)) {
        return std::nullopt;
    }
    auto numView = str.substr(prefix.size(), str.size() - prefix.size() - suffix.size());
    if (auto res = numFromString<int>(numView)) {
        return res.unwrap();
    }
    return std::nullopt;
}

static std::string remapAssetPath(const char* path) {
    if (!path) return "";
    std::string_view str(path);

    // 1. Backgrounds
    if (auto id = parseAssetID(str, "game_bg_", "_001.png", 18)) {
        int finalID = (s_requestedBgID > 0) ? s_requestedBgID : *id;
        return fmt::format("game_bg_{:03d}_001.png", std::clamp(finalID, 1, MAX_BG_ID));
    }

    // 2. Grounds (Primary & Secondary)
    if (auto id = parseAssetID(str, "groundSquare_", "_001.png", 23)) {
        int finalID = (s_requestedGroundID > 0) ? s_requestedGroundID : *id;
        return fmt::format("groundSquare_{:03d}_001.png", std::clamp(finalID, 1, MAX_GROUND_ID));
    }
    if (auto id = parseAssetID(str, "groundSquare_", "_2_001.png", 25)) {
        int finalID = (s_requestedGroundID > 0) ? s_requestedGroundID : *id;
        return fmt::format("groundSquare_{:03d}_2_001.png", std::clamp(finalID, 1, MAX_GROUND_ID));
    }

    // 3. Middlegrounds
    if (auto id = parseAssetID(str, "fg_", "_001.png", 13)) {
        int finalID = (s_requestedMgID > 0) ? s_requestedMgID : *id;
        return fmt::format("fg_{:03d}_001.png", std::clamp(finalID, 1, MAX_MG_ID));
    }
    if (auto id = parseAssetID(str, "fg_", "_2_001.png", 15)) {
        int finalID = (s_requestedMgID > 0) ? s_requestedMgID : *id;
        return fmt::format("fg_{:03d}_2_001.png", std::clamp(finalID, 1, MAX_MG_ID));
    }

    // 4. Fonts
    if (auto id = parseAssetID(str, "gjFont", ".png", 12)) {
        int finalID = (s_requestedFontID > 0) ? s_requestedFontID : *id;
        return fmt::format("gjFont{:03d}.png", std::clamp(finalID, 1, MAX_FONT_ID));
    }
    if (auto id = parseAssetID(str, "gjFont", ".fnt", 12)) {
        int finalID = (s_requestedFontID > 0) ? s_requestedFontID : *id;
        return fmt::format("gjFont{:03d}.fnt", std::clamp(finalID, 1, MAX_FONT_ID));
    }

    return std::string(str);
}

class $modify(MyTextureCache, CCTextureCache) {
    CCTexture2D* addImage(const char* fileimage, bool idk) {
        std::string remapped = remapAssetPath(fileimage);
        return CCTextureCache::addImage(remapped.c_str(), idk);
    }
};