#include <Geode/modify/EditorPauseLayer.hpp>
#include <Geode/modify/EditLevelLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/CreatorLayer.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include "Manager.hpp"
#include "Utils.hpp"

using namespace geode::prelude;

class $modify(MyMenuLayer, MenuLayer) {

	bool init() {
		if (!MenuLayer::init()) return false;

		const auto manager = Manager::getSharedInstance();
		if (!manager->userAgentBareMinimumAcquired) {
			const auto loader = Loader::get();
			manager->gameVer = loader->getGameVersion();
			manager->loaderVer = loader->getVersion().toNonVString();
			manager->modVer = Mod::get()->getVersion().toNonVString();
			manager->platformName = GEODE_PLATFORM_NAME;
			manager->userAgentBareMinimumAcquired = true;
		}

		Utils::findBearingWebAPI(Utils::getDouble("userLatitude"), Utils::getDouble("userLongitude"));
		Utils::addQiblaFinderButton(getChildByIDRecursive("bottom-menu"), this, menu_selector(MyMenuLayer::onQibla));

		return true;
	}

	void onQibla(CCObject* sender) { Utils::handleQibla(); }
};

class $modify(MyPauseLayer, PauseLayer) {
	void customSetup() {
		PauseLayer::customSetup();
		Utils::addQiblaFinderButton(getChildByIDRecursive("left-button-menu"), this, menu_selector(MyPauseLayer::onQibla));
	}
	void onQibla(CCObject* sender) { Utils::handleQibla(); }
};

class $modify(MyEditLevelLayer, EditLevelLayer) {
	bool init(GJGameLevel* p0) {
		if (!EditLevelLayer::init(p0)) return false;
		Utils::addQiblaFinderButton(getChildByIDRecursive("level-actions-menu"), this, menu_selector(MyEditLevelLayer::onQibla));
		return true;
	}
	void onQibla(CCObject* sender) { Utils::handleQibla(); }
};

class $modify(MyCreatorLayer, CreatorLayer) {
	bool init() {
		if (!CreatorLayer::init()) return false;
		Utils::addQiblaFinderButton(getChildByIDRecursive("bottom-left-menu"), this, menu_selector(MyCreatorLayer::onQibla));
		return true;
	}
	void onQibla(CCObject* sender) { Utils::handleQibla(); }
};

class $modify(MyEditorPauseLayer, EditorPauseLayer) {
	bool init(LevelEditorLayer* lel) {
		if (!EditorPauseLayer::init(lel)) return false;
		Utils::addQiblaFinderButton(getChildByIDRecursive("settings-menu"), this, menu_selector(MyEditorPauseLayer::onQibla), CircleBaseColor::Green, CircleBaseSize::Small, 0.85f);
		return true;
	}
	void onQibla(CCObject* sender) { Utils::handleQibla(); }
};

class $modify(MyLevelInfoLayer, LevelInfoLayer) {
	bool init(GJGameLevel* p0, bool p1) {
		if (!LevelInfoLayer::init(p0, p1)) return false;
		Utils::addQiblaFinderButton(getChildByIDRecursive("left-side-menu"), this, menu_selector(MyLevelInfoLayer::onQibla));
		return true;
	}
	void onQibla(CCObject* sender) { Utils::handleQibla(); }
};