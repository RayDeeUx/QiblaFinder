#include <Geode/loader/SettingV3.hpp>
#include "Settings.hpp"
#include "Utils.hpp"

using namespace geode::prelude;

$on_mod(Loaded) {
	(void) Mod::get()->registerCustomSettingType("privacypolicywaiverofliability", &MyButtonSettingV3::parse);
	(void) Mod::get()->registerCustomSettingType("wikipediacitieslist", &MyButtonSettingV3::parse);
	(void) Mod::get()->registerCustomSettingType("wikimap", &MyButtonSettingV3::parse);
	listenForSettingChanges<double>("userLatitude", [](double userLatitude) {
		if (Utils::getBool("useAPI")) Utils::findBearingWebAPI(userLatitude, Utils::getDouble("userLongitude"));
		else Utils::findBearing();
	});
	listenForSettingChanges<double>("userLongitude", [](double userLongitude) {
		if (Utils::getBool("useAPI")) Utils::findBearingWebAPI(Utils::getDouble("userLatitude"), userLongitude);
		else Utils::findBearing();
	});
	listenForSettingChanges<bool>("useAPI", [](bool useAPI) {
		if (useAPI) Utils::findBearingWebAPI(Utils::getDouble("userLatitude"), Utils::getDouble("userLongitude"));
		else Utils::findBearing();
	});
}
