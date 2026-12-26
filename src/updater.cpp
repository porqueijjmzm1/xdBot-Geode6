#include "includes.hpp"

#include <Geode/modify/MenuLayer.hpp>
#include <Geode/utils/web.hpp>

#include <fstream>

// Auto updater: checks the latest GitHub release of this port and, if it is newer
// than the installed version, downloads its zilko.xdbot.geode over the installed
// package. The new version loads on the next restart.

namespace {
    constexpr auto UPDATE_REPO = "porqueijjmzm1/xdBot-Geode6";
    constexpr auto ASSET_NAME = "zilko.xdbot.geode";
    constexpr auto USER_AGENT = "xdBot-Geode6-Updater";

    bool s_checked = false;
    bool s_busy = false;

    struct ReleaseInfo {
        VersionInfo version;
        std::string tag;
        std::string downloadUrl;
        std::string notes;
    };

    std::optional<ReleaseInfo> parseRelease(matjson::Value const& json) {
        auto tag = json["tag_name"].asString();
        if (!tag) return std::nullopt;

        std::string tagStr = tag.unwrap();
        std::string verStr = tagStr;
        if (!verStr.empty() && (verStr[0] == 'v' || verStr[0] == 'V')) verStr.erase(0, 1);

        auto version = VersionInfo::parse(verStr);
        if (!version) return std::nullopt;

        if (json["draft"].asBool().unwrapOr(false) || json["prerelease"].asBool().unwrapOr(false))
            return std::nullopt;

        auto assets = json["assets"].asArray();
        if (!assets) return std::nullopt;

        for (auto const& asset : assets.unwrap()) {
            if (asset["name"].asString().unwrapOr("") != ASSET_NAME) continue;

            auto url = asset["browser_download_url"].asString();
            if (!url) continue;

            return ReleaseInfo {
                version.unwrap(),
                tagStr,
                url.unwrap(),
                json["body"].asString().unwrapOr("")
            };
        }

        return std::nullopt;
    }

    bool looksLikeGeodePackage(ByteVector const& data) {
        // .geode files are zip archives: "PK\x03\x04", and never tiny
        return data.size() > 64 * 1024
            && data[0] == 'P' && data[1] == 'K' && data[2] == 0x03 && data[3] == 0x04;
    }

    Result<> installPackage(ByteVector const& data) {
        std::filesystem::path target = xdb::stdPath(Mod::get()->getPackagePath());
        if (target.empty())
            return Err("Could not find the installed package path");

        std::filesystem::path temp = target;
        temp += ".download";

        {
            std::ofstream out(temp, std::ios::binary | std::ios::trunc);
            if (!out) return Err("Could not write the downloaded file");
            out.write(reinterpret_cast<char const*>(data.data()), static_cast<std::streamsize>(data.size()));
            if (!out) return Err("Could not write the downloaded file");
        }

        std::error_code ec;
        std::filesystem::rename(temp, target, ec);
        if (ec) {
            // Fall back to copy + remove if rename across the file fails
            ec.clear();
            std::filesystem::copy_file(temp, target, std::filesystem::copy_options::overwrite_existing, ec);
            std::filesystem::remove(temp);
            if (ec) return Err(fmt::format("Could not replace the mod file: {}", ec.message()));
        }

        return Ok();
    }

    void onInstalled(ReleaseInfo const& release) {
        std::string notes = release.notes;
        if (notes.size() > 400) notes = notes.substr(0, 400) + "...";

        geode::createQuickPopup(
            "xdBot Updated",
            fmt::format(
                "<cg>xdBot {}</c> was downloaded.\nRestart the game to use it.{}{}",
                release.version.toVString(),
                notes.empty() ? "" : "\n\n",
                notes
            ),
            "Later", "Restart",
            [](auto, bool restart) {
                if (restart) geode::utils::game::restart(true);
            }
        );
    }

    void downloadUpdate(ReleaseInfo release) {
        log::info("Downloading xdBot {} from {}", release.tag, release.downloadUrl);

        web::WebRequest req;
        req.userAgent(USER_AGENT);
        req.followRedirects(true);
        req.timeout(asp::Duration::fromSecs(120));

        async::spawn(req.get(release.downloadUrl), [release](web::WebResponse res) {
            s_busy = false;

            if (!res.ok()) {
                log::warn("Update download failed: HTTP {} {}", res.code(), res.errorMessage());
                return;
            }

            auto const& data = res.data();
            if (!looksLikeGeodePackage(data)) {
                log::warn("Update download is not a valid .geode package ({} bytes)", data.size());
                return;
            }

            if (auto ok = installPackage(data); !ok) {
                log::warn("Failed to install update: {}", ok.unwrapErr());
                Notification::create("xdBot update failed to install", NotificationIcon::Error)->show();
                return;
            }

            log::info("Installed xdBot {}", release.tag);
            onInstalled(release);
        });
    }

    void checkForUpdates() {
        if (s_busy) return;
        s_busy = true;

        web::WebRequest req;
        req.userAgent(USER_AGENT);
        req.header("Accept", "application/vnd.github+json");
        req.timeout(asp::Duration::fromSecs(20));

        auto url = fmt::format("https://api.github.com/repos/{}/releases/latest", UPDATE_REPO);

        async::spawn(req.get(url), [](web::WebResponse res) {
            if (!res.ok()) {
                // 404 = no releases yet (or repo not public); stay quiet
                log::info("Update check skipped: HTTP {}", res.code());
                s_busy = false;
                return;
            }

            auto json = res.json();
            if (!json) {
                s_busy = false;
                return;
            }

            auto release = parseRelease(json.unwrap());
            if (!release) {
                log::info("Update check: latest release has no usable {}", ASSET_NAME);
                s_busy = false;
                return;
            }

            VersionInfo current = Mod::get()->getVersion();
            if (!(release->version > current)) {
                log::info("xdBot is up to date ({})", current.toVString());
                s_busy = false;
                return;
            }

            log::info("xdBot update available: {} -> {}", current.toVString(), release->version.toVString());
            Notification::create(
                fmt::format("Downloading xdBot {}...", release->version.toVString()),
                NotificationIcon::Loading
            )->show();

            downloadUpdate(*release);
        });
    }
}

class $modify(XDBUpdaterMenuLayer, MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) return false;

        if (!s_checked && Mod::get()->getSettingValue<bool>("auto_update")) {
            s_checked = true;
            checkForUpdates();
        }

        return true;
    }
};
