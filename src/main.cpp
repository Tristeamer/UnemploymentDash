#include <Geode/Geode.hpp>
#include <Geode/utils/general.hpp>
#include <Geode/modify/MenuLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <curl/curl.h>

using namespace geode::prelude;

// run email function whenever the player dies
class $modify(PlayerObject) {    
    void playDeathEffect() {
        PlayerObject::playDeathEffect();
        geode::log::info("player died xd");
        
        }
};

// add a settings button to the menu screen
class $modify(MenuLayer) {
    bool init() {
        if (!MenuLayer::init()) {
            return false;
        }

        return true;
    }

};

// add a text counter to the play layer to display emails sent
class $modify(PlayLayer) {
    struct Fields {
        int emails = -1;
        CCLabelBMFont* label = CCLabelBMFont::create("Emails sent: 0", "bigFont.fnt");
    };

    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) {
            return false;
        }

        // format the label
        auto winSize = CCDirector::get()->getWinSize();
        m_fields->label->setColor(ccc3(255,0,0));
        m_fields->label->setScale(0.7);
        m_fields->label->setPosition({winSize.width / 2, winSize.height - 30});
        this->addChild(m_fields->label);

        return true;
    }
 
    void updateAttempts() {
        PlayLayer::updateAttempts();
        m_fields->emails++;

        // create the updated label text and update the label
        std::string labelString = "Emails sent: ";
        labelString = labelString.append(numToAbbreviatedString(m_fields->emails));
        char labelText[labelString.length()];

        int i = 0;
        while (i < labelString.length()){
            labelText[i] = labelString[i];
            i++;
        }

        m_fields->label->setString(labelText);
    }

};