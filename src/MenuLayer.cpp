#include <Geode/modify/MenuLayer.hpp>
#include "Manager.hpp"
#include "Utils.hpp"

using namespace geode::prelude;

class $modify(MyMenuLayer, MenuLayer) {

	bool init() {
		if (!MenuLayer::init()) {
			return false;
		}

		Utils::findBearingWebAPI(Utils::getDouble("userLatitude"), Utils::getDouble("userLongitude"));

		const auto manager = Manager::getSharedInstance();
		if (!manager->userAgentBareMinimumAcquired) {
			const auto loader = Loader::get();
			manager->gameVer = loader->getGameVersion();
			manager->loaderVer = loader->getVersion().toNonVString();
			manager->modVer = Mod::get()->getVersion().toNonVString();
			manager->platformName = GEODE_PLATFORM_NAME;
			manager->userAgentBareMinimumAcquired = true;
		}

		if (!Utils::modEnabled()) return true;

		Utils::addQiblaFinderButton(getChildByIDRecursive("bottom-menu"), this, menu_selector(MyMenuLayer::onQiblaFinder));

		return true;
	}

	void onQiblaFinder(CCObject* sender) {
		if (!Utils::modEnabled()) return;
		if (CCKeyboardDispatcher::get()->getShiftKeyPressed()) return Utils::openModSettings();
		Utils::showBearing();
	}
};