#include "QiblaAlert.hpp"

using namespace geode::prelude;

QiblaAlert* QiblaAlert::create(char const* title, const std::string& desc, char const* btn) {
	auto* ret = new QiblaAlert();
	if (ret && ret->init(title, desc, btn)) {
		ret->autorelease();
		return ret;
	}
	CC_SAFE_DELETE(ret);
	return nullptr;
}

bool QiblaAlert::init(char const* title, const std::string& desc, char const* btn) {
	if (!FLAlertLayer::init(nullptr, title, desc, btn, nullptr, 420.f, false, 300.f, .69f)) return false;

	if (Loader::get()->isModLoaded("timestepyt.deltarune_textboxes")) {
		auto object = DialogObject::create(title, desc, 20, 1.f, true, ccc3(255, 255, 255));
		auto layer = DialogLayer::createDialogLayer(object, nullptr, 1);
		layer->m_delegate = this;
	}

	return true;
}

void QiblaAlert::dialogClosed(DialogLayer* layer) {
	this->removeFromParentAndCleanup(true);
}