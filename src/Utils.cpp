#include <Geode/ui/GeodeUI.hpp>
#include <Geode/utils/web.hpp>
#include "QiblaAlert.hpp"
#include "Manager.hpp"
#include "Utils.hpp"
#include <cmath>
#include <regex>
#include <random>

static const std::regex decimalPointsRegex(R"(^-?[\d]+([\.\,]\d*)?$)", std::regex::optimize | std::regex::icase);

namespace Utils {

	template<class T> T getSetting(const std::string_view setting) { return Mod::get()->getSettingValue<T>(setting); }

	bool getBool(const std::string_view setting) { return getSetting<bool>(setting); }
	
	int64_t getInt(const std::string_view setting) { return getSetting<int64_t>(setting); }
	
	double getDouble(const std::string_view setting) { return getSetting<double>(setting); }

	std::string getString(const std::string_view setting) { return getSetting<std::string>(setting); }

	ccColor3B getColor(const std::string_view setting) { return getSetting<ccColor3B>(setting); }

	ccColor4B getColorAlpha(const std::string_view setting) { return getSetting<ccColor4B>(setting); }

	bool modEnabled() { return getBool("enabledQibla"); }
	
	bool isModLoaded(const std::string &modID) { return Loader::get()->isModLoaded(modID); }

	Mod* getMod(const std::string &modID) { return Loader::get()->getLoadedMod(modID); }

	std::string getModVersion(const Mod* mod) { return mod->getVersion().toNonVString(); }

	void openModSettings() { geode::openSettingsPopup(Mod::get()); }

	void handleQibla() {
		if (!Utils::modEnabled()) return;
		if (CCKeyboardDispatcher::get()->getShiftKeyPressed()) return Utils::openModSettings();
		Utils::showBearing();
	}

	void addQiblaFinderButton(CCNode *node, CCLayer* layer, cocos2d::SEL_MenuHandler callback, CircleBaseColor color, CircleBaseSize size, float scale) {
		if (!Utils::modEnabled() || !node) return;
		auto btn = CCMenuItemSpriteExtra::create(
			CircleButtonSprite::create(CCSprite::create("kaaba.png"_spr), color, size),
			layer,
			callback
		);
		btn->setID("qibla-finder-button"_spr);
		btn->setScale(scale);
		node->addChild(btn);
		node->updateLayout();
	}

	double findBearing(double latitude, double longitude) {
		const auto userLatitude = static_cast<float>(Utils::getDouble("userLatitude")) * PI / 180;
		const auto userLongitude = static_cast<float>(Utils::getDouble("userLongitude")) * PI / 180;

		const auto crudeBearing = 180.0 * atan2(
			sin(longitude - userLongitude) * cos(latitude),
			cos(userLatitude) * sin(latitude) - sin(userLatitude) * cos(latitude) * cos(longitude - userLongitude)
		) / PI;

		int bearing = static_cast<int>(crudeBearing + 360.0);
		double bearingDecimal = 0.0;
		std::string crudeBearingAsString = fmt::format("{}", crudeBearing);
		std::string crudeBearingTrailingDecimal;

		// regex: ^-?[\d]+([\.\,]\d*)?$
		// url: https://regex101.com/r/uop2Q8/1

		std::smatch match;
		bool matches = std::regex_match(crudeBearingAsString, match, decimalPointsRegex);
		if (matches && !match.empty() && match.size() == 2) {
			log::info("\noriginal: {}\nmatch[1].str(): {}", crudeBearing, match[1].str());
			crudeBearingTrailingDecimal = match[1].str();
			auto crudeAsResult = utils::numFromString<double>(crudeBearingTrailingDecimal);
			bearingDecimal = crudeAsResult.unwrapOr(0.0);
		}

		bearing = bearing % 360;

		float result = bearing;
		if (crudeBearing < 0.0) {
			result = bearing - bearingDecimal;
		} else if (crudeBearing > 0.0) {
			result = bearing + bearingDecimal;
		}

		Manager::getSharedInstance()->direction = result;
		return result;
	}

	void findBearingWebAPI(double userLatitude = getDouble("userLatitude"), double userLongitude = getDouble("userLongitude")) {
		if (!Utils::modEnabled()) return;
		const auto manager = Manager::getSharedInstance();
		const auto gm = GameManager::get();
		std::string chosenUserAgent = fmt::format("GeometryDash/{}/Geode/{}/{}/QiblaFinder/{}/{}/{}", manager->gameVer, manager->platformName, manager->loaderVer, manager->modVer, gm->m_playerName, gm->m_bootups);
		const int randInt = getRandInt();
		if (randInt == 1) {
			chosenUserAgent = fmt::format("QiblaFinder/{} (Geode; {} {}; {}:{}) GeometryDash/{}",
				manager->modVer, manager->platformName, manager->loaderVer,
				gm->m_playerName, gm->m_bootups, manager->gameVer);
		} else if (randInt == 2) {
			chosenUserAgent = fmt::format("{} ({} bootup(s)) using QiblaFinder v{} on {}, Geode v{} and GeometryDash v{}",
				gm->m_playerName, gm->m_bootups, manager->modVer,
				manager->platformName, manager->loaderVer, manager->gameVer);
		} else if (randInt == 3) {
			chosenUserAgent = fmt::format("QiblaFinder v{}, Geode v{} ({}), GeometryDash v{}, {} v{}",
				manager->modVer, manager->loaderVer, manager->platformName,
				manager->gameVer, gm->m_playerName, gm->m_bootups);
		} else if (randInt == 4) {
			chosenUserAgent = fmt::format("{}/{} geode.loader/{} robtop.geometrydash/{}_{} {}/{}",
				Mod::get()->getID(), manager->modVer, manager->modVer, manager->platformName,
				manager->gameVer, gm->m_playerName, gm->m_bootups);
		} else if (randInt != 0) {
			chosenUserAgent = "";
		}
		log::info("=== user agent debug info ===\nchosen user agent string:\n\t{}\nrandInt:\t{}", chosenUserAgent, randInt);
		auto req = web::WebRequest();

		req.userAgent(chosenUserAgent);

		req.header("Content-Type", "application/json");
		req.timeout(std::chrono::seconds(5));

		std::string formattedURL = fmt::format("https://api.aladhan.com/v1/qibla/{}/{}", userLatitude, userLongitude);

		/*
		req.get(formattedURL).listen([] (web::WebResponse* res) {
			auto manager = Manager::getSharedInstance();
			manager->requestFailed = true;

			if (!res->ok() || res->code() != 200) return Utils::logErrorLocalBearing("ALADHAN REQUEST FAILED.", fmt::format("res->code(): {}", res->code()));
			log::info("success?");

			auto resStr = res->string();
			if (resStr.isErr()) return Utils::logErrorLocalBearing("tried treating web response as string and errored.");

			std::string str = resStr.unwrap();
			if (str.empty()) return Utils::logErrorLocalBearing("tried parsing web response and got empty string instead.");

			auto parsedJson = matjson::parse(str);
			if (parsedJson.isErr()) return Utils::logErrorLocalBearing("tried treating web response as JSON and errored.");

			auto json = parsedJson.unwrap();
			if (!json.contains("code") || json["code"].asInt().unwrapOr(-1) != 200) return Utils::logErrorLocalBearing("json is valid, however HTTP code 200 was not found:", str);
			if (!json.contains("data")) return Utils::logErrorLocalBearing("json is valid, however there is no \"data\" key:", str);

			auto dataConfirmed = json["data"];
			if (!dataConfirmed.contains("direction")) return Utils::logErrorLocalBearing("json is valid and \"data\" key exists, however there is no \"direction\" key:", str);

			log::info("json is valid, \"data\" key exists, and \"direction\" key exists:\n====\n{}\n====", str);

			auto unwrappedDirection = dataConfirmed["direction"].asDouble();
			if (unwrappedDirection.isErr()) return Utils::logErrorLocalBearing("however the \"direction\" key could not be parsed into a double");

			manager->direction = unwrappedDirection.unwrap();
			manager->requestFailed = false;
		}, [](auto) {
		}, []() {
			Utils::logErrorLocalBearing("web request cancelled.");
		});
		*/

		Manager::getSharedInstance()->dummyListener.spawn(
			req.get(formattedURL),
			[] (web::WebResponse res) {
				auto manager = Manager::getSharedInstance();
				manager->requestFailed = true;

				if (!res.ok() || res.code() != 200) return Utils::logErrorLocalBearing("ALADHAN REQUEST FAILED.", fmt::format("res.code(): {}", res.code()));
				log::info("success?");

				auto resStr = res.string();
				if (resStr.isErr()) return Utils::logErrorLocalBearing("tried treating web response as string and errored.");

				std::string str = resStr.unwrap();
				if (str.empty()) return Utils::logErrorLocalBearing("tried parsing web response and got empty string instead.");

				auto parsedJson = matjson::parse(str);
				if (parsedJson.isErr()) return Utils::logErrorLocalBearing("tried treating web response as JSON and errored.");

				auto json = parsedJson.unwrap();
				if (!json.contains("code") || json["code"].asInt().unwrapOr(-1) != 200) return Utils::logErrorLocalBearing("json is valid, however HTTP code 200 was not found:", str);
				if (!json.contains("data")) return Utils::logErrorLocalBearing("json is valid, however there is no \"data\" key:", str);

				auto dataConfirmed = json["data"];
				if (!dataConfirmed.contains("direction")) return Utils::logErrorLocalBearing("json is valid and \"data\" key exists, however there is no \"direction\" key:", str);

				log::info("json is valid, \"data\" key exists, and \"direction\" key exists:\n====\n{}\n====", str);

				auto unwrappedDirection = dataConfirmed["direction"].asDouble();
				if (unwrappedDirection.isErr()) return Utils::logErrorLocalBearing("however the \"direction\" key could not be parsed into a double");

				manager->direction = unwrappedDirection.unwrap();
				manager->requestFailed = false;
			}
		);
	}

	void logErrorLocalBearing(const std::string& error, const std::string& originalOutput) {
		log::info("{}", error);
		Manager::getSharedInstance()->direction = Utils::findBearing();
		if (originalOutput.empty()) return;
		if (error == "ALADHAN REQUEST FAILED.") log::info("\n====\n{}\n====", originalOutput);
	}

	void showBearing() {
		if (!Utils::modEnabled()) return;
		const auto manager = Manager::getSharedInstance();
		const bool useAPI = Utils::getBool("useAPI");

		if (useAPI) Utils::findBearingWebAPI(Utils::getDouble("userLatitude"), Utils::getDouble("userLongitude"));
		float bearing = Utils::findBearing();

		if (useAPI) bearing = manager->direction;
		if (bearing == -1.0f) return;

		double latitude = Utils::getDouble("userLatitude");
		std::string latitudeDirection = latitude > 0 ? "N" : "S";
		double longitude = Utils::getDouble("userLongitude");
		std::string longitudeDirection = longitude > 0 ? "E" : "W";

		std::string result;
		if (!Utils::getBool("hideCoordinates")) result = fmt::format("The absolute bearing of The Kaaba is <cj>{:.2f} degrees</c> from <cl>({:.2f}{}, {:.2f}{})</c>.", bearing, std::abs(latitude), latitudeDirection, std::abs(longitude), longitudeDirection);
		else result = fmt::format("The absolute bearing of The Kaaba is <cj>{:.2f} degrees</c> from the coordinates in your mod settings.", bearing);
		if (!useAPI) result = result.append("\n<cy>This was a local calculation, and may be</c> <co>inaccurate</c> <cy>by ~1 degree.</c>\n<cy>AlAdhan is</c> <cr>not enabled</c> <cy>in the settings.</c>");
		else if (manager->requestFailed && useAPI) result = result.append("\n<cy>This was a local calculation, and may be</c> <co>inaccurate</c> <cy>by ~1 degree.</c>\n<cy>AlAdhan is currently</c> <cr>unavailable</c><cy>.</c>");

		auto alert = QiblaAlert::create("QiblaFinder", result, "OK");
		auto mainLayer = alert->m_mainLayer;
		if (!mainLayer) return;

		const auto textArea = mainLayer->getChildByType<TextArea>(0);
		const auto background = mainLayer->getChildByType<CCScale9Sprite>(0);
		const auto mainMenu = mainLayer->getChildByType<CCMenu>(0);
		const auto title = mainLayer->getChildByType<CCLabelBMFont>(0);
		if (!background || !textArea || !title || !mainMenu) return;

		/*
			"harcoded sizes and positions bad!!!!"
			- 420.f width and 300.f height are tried-and-true sizes regardless of device aspect ratio
			  (any wider and you're a j##k##s, any taller and you're overcompensating for something)
			- moving main menu to 42.4f is fine as it is relative to the 300.f height earlier (tried-and-true)
			- everything other "magic number" was derived from extensive testing
			- all other positioning is relative to pre-established positions from calling the ::create() function
			TL;DR: "TSIDDAHN!" -Ego Nwodim, 2024 [citation needed]
		*/

		background->setContentSize({420.f, 300.f});

		const auto textOffset = (manager->requestFailed || !useAPI) ? 60 : 82.5;
		const auto deltarune = Utils::isModLoaded("timestepyt.deltarune_textboxes");
		const auto deltaruneOffset = !deltarune ? 0 : 70;
		const auto compassOffset = deltarune ? 0 : (manager->requestFailed || !useAPI) ? 35 : 15;

		if (!deltarune) {
			textArea->setPositionY(textArea->getPositionY() + textOffset);
			title->setPositionY(title->getPositionY() + textOffset);
			mainMenu->setPositionY(42.4f);
		}

		auto compass = CCSprite::create("compass.png"_spr);
		compass->setScale(.95f);
		compass->setPosition(CCScene::get()->getContentSize() / 2);
		compass->setPositionY(compass->getPositionY() - compassOffset + deltaruneOffset);
		compass->setZOrder(title->getZOrder() + 1);
		compass->setID("compass-sprite"_spr);
		mainLayer->addChild(compass);

		auto needle = CCSprite::create("needle.png"_spr);
		needle->setPosition(compass->getPosition());
		needle->setZOrder(compass->getZOrder() + 1);
		needle->setID("needle-sprite"_spr);
		needle->setRotation(Utils::getBool("compassAnimations") ? 0 : bearing);
		mainLayer->addChild(needle);

		auto needleCenter = CCSprite::create("needle-center.png"_spr);
		needleCenter->setPosition(needle->getPosition());
		needleCenter->setZOrder(needle->getZOrder() + 1);
		needleCenter->setID("needle-center-sprite"_spr);
		mainLayer->addChild(needleCenter);

		alert->show();

		if (deltarune) {
			auto currentScene = CCDirector::get()->getRunningScene();
			auto deltaruneLayer = static_cast<FLAlertLayer*>(currentScene->getChildByID("FLAlertLayer"));
			alert->setVisible(false);
			deltaruneLayer->setTouchPriority(alert->getTouchPriority() - 1);
			
			auto imageNode = deltaruneLayer->m_mainLayer->getChildByID("timestepyt.deltarune_textboxes/image-node");
			if (imageNode) {
				auto characterSprite = imageNode->getChildByType<CCSprite>(0);
				auto pos = characterSprite->getPosition();
				
				compass->setPosition(pos);
				needle->setPosition(pos);
				needleCenter->setPosition(pos);
				compass->setScale(.875f);
				needle->setScale(.875f);
				needleCenter->setScale(.875f);
				imageNode->addChild(compass);
				imageNode->addChild(needle);
				imageNode->addChild(needleCenter);
				
				characterSprite->removeFromParentAndCleanup(true);
			}
			auto clippingNode = alert->m_mainLayer->getChildByID("timestepyt.deltarune_textboxes/content-text-area");
			CCArrayExt<TextArea*> textAreas = clippingNode->getChildren();
			for (auto textArea : textAreas) {
				auto mlbmf = textArea->getChildByType<MultilineBitmapFont>(0);
				CCArrayExt<CCLabelBMFont*> labels = mlbmf->getChildren();
				for (auto label : labels) {
					label->setString(" ");
				}
			}
		}

		if (!Utils::getBool("compassAnimations")) return;

		compass->runAction(CCFadeIn::create(.5f));
		needleCenter->runAction(CCFadeIn::create(.5f));
		needle->runAction(CCFadeIn::create(.5f));
		needle->runAction(CCSequence::create(
			CCEaseExponentialInOut::create(CCRotateBy::create(1.f, 360 + bearing)), nullptr
		));
	}

	int getRandInt(int min, int max) {
		std::random_device rd;
		std::mt19937 rng(rd());
		std::uniform_int_distribution<int> uni(min, max);
		return uni(rng);
	}
}
