#pragma once

class QiblaAlert : public FLAlertLayer, DialogDelegate {
protected:
	bool init(char const* title, const std::string& desc, char const* btn);

public:
	static QiblaAlert* create(char const* title, const std::string& desc, char const* btn);
	void dialogClosed(DialogLayer* layer) override;
};