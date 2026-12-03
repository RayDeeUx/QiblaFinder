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
		Utils::addQiblaFinderButton(this->getChildByIDRecursive("bottom-menu"), this, menu_selector(MyMenuLayer::onQibla));
		return true;
	}

	void onQibla(CCObject* sender) { Utils::handleQibla(); }
};

$on_game(Loaded) {
	Manager* manager = Manager::getSharedInstance();
	Loader* loader = Loader::get();
	manager->gameVer = loader->getGameVersion();
	manager->loaderVer = loader->getVersion().toNonVString();
	manager->modVer = Mod::get()->getVersion().toNonVString();
	manager->platformName = GEODE_PLATFORM_NAME;

	Utils::findBearingWebAPI(Utils::getDouble("userLatitude"), Utils::getDouble("userLongitude"));
}

class $modify(MyPauseLayer, PauseLayer) {
	void customSetup() {
		PauseLayer::customSetup();
		Utils::addQiblaFinderButton(this->getChildByIDRecursive("left-button-menu"), this, menu_selector(MyPauseLayer::onQibla));
	}
	void onQibla(CCObject* sender) { Utils::handleQibla(); }
};

class $modify(MyEditLevelLayer, EditLevelLayer) {
	bool init(GJGameLevel* p0) {
		if (!EditLevelLayer::init(p0)) return false;
		Utils::addQiblaFinderButton(this->getChildByIDRecursive("level-actions-menu"), this, menu_selector(MyEditLevelLayer::onQibla));
		return true;
	}
	void onQibla(CCObject* sender) { Utils::handleQibla(); }
};

class $modify(MyCreatorLayer, CreatorLayer) {
	bool init() {
		if (!CreatorLayer::init()) return false;
		Utils::addQiblaFinderButton(this->getChildByIDRecursive("bottom-left-menu"), this, menu_selector(MyCreatorLayer::onQibla));
		return true;
	}
	void onQibla(CCObject* sender) { Utils::handleQibla(); }
};

class $modify(MyEditorPauseLayer, EditorPauseLayer) {
	bool init(LevelEditorLayer* lel) {
		if (!EditorPauseLayer::init(lel)) return false;

		auto settingsMenu = this->getChildByID("settings-menu");
		if (!settingsMenu) return true;

		auto bg = NineSlice::create("GJ_button_05.png");
		bg->setContentSize({82.f, 26.f});

		geode::Label* label = Label::create("QiblaFinder", "bigFont.fnt");
		label->setLimitLabelWidth(56.f, 0.5f, 0.01f);
		label->setID("qiblafinder-button-label"_spr);

		CCSprite* sprite = CCSprite::create("kaaba.png"_spr);
		sprite->setScale(.15f);
		sprite->setID("qiblafinder-button-sprite"_spr);

		bg->addChild(label);
		bg->addChild(sprite);
		bg->setLayout(SimpleRowLayout::create()->setGap(5.f)->setMainAxisScaling(AxisScaling::Scale)->setCrossAxisScaling(AxisScaling::Scale)->setPadding({8.f, 4.f, 8.f, 6.f}));
		bg->setID("qiblafinder-button-background-sprite"_spr);

		CCMenuItemSpriteExtra* btn = CCMenuItemSpriteExtra::create(bg, this, menu_selector(MyEditorPauseLayer::onQibla));
		btn->setID("qiblafinder-button"_spr);

		settingsMenu->addChild(btn);

		settingsMenu->runAction(geode::cocos::CallFuncExt::create([btnRef = geode::Ref(btn), settingsMenuRef = geode::Ref(settingsMenu)]() {
			btnRef->setZOrder(-20261203);
			settingsMenuRef->updateLayout();
		}));

		return true;
	}
	void onQibla(CCObject* sender) { Utils::handleQibla(); }
};

class $modify(MyLevelInfoLayer, LevelInfoLayer) {
	bool init(GJGameLevel* p0, bool p1) {
		if (!LevelInfoLayer::init(p0, p1)) return false;
		Utils::addQiblaFinderButton(this->getChildByIDRecursive("left-side-menu"), this, menu_selector(MyLevelInfoLayer::onQibla));
		return true;
	}
	void onQibla(CCObject* sender) { Utils::handleQibla(); }
};
