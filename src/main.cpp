#include <Geode/Geode.hpp>
#include <Geode/utils/general.hpp>
#include <Geode/modify/PlayerObject.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/LevelInfoLayer.hpp>
#include <Geode/modify/EndLevelLayer.hpp>
#include <Geode/modify/LevelSelectLayer.hpp>
#include <Geode/utils/async.hpp>
#include <curl/curl.h>
#include "../include/unemployment.hpp"

using namespace geode::prelude;

bool isUDashEnabled = false;
int emailsSent = 0;
char payload_text[1024]; // i feel like this is a genuinely horrible way to do this

struct upload_status {
  size_t bytes_read;
};
 
class $modify(LevelInfoLayer) {

    bool init(GJGameLevel* level, bool challenge){
        if (!LevelInfoLayer::init(level, challenge)) {
            return false;
        }
        
        // reset these so that it doesn't break too badly
        isUDashEnabled = false;
        emailsSent = 0;

        auto menu = CCMenu::create();
        addChild(menu);

        auto modLabel = CCLabelBMFont::create("Unemployment Dash", "bigFont.fnt");
        modLabel->setColor(ccc3(255, 0, 0));
        modLabel->setPosition(-215.f, 70.f);
        modLabel->setScale(0.3);
        menu->addChild(modLabel);

        auto modToggle = CCMenuItemExt::createTogglerWithStandardSprites(
            0.7f,
            [this] (CCMenuItemToggler* sender) {
                if (!sender->isToggled()) {
                    isUDashEnabled = true;
                } else {
                    isUDashEnabled = false;
                }
            }
        );

        modToggle->setPosition(-215.f, 50.f);
        menu->addChild(modToggle);

        return true;
    }

};

class $modify(LevelSelectLayer) {
    bool init(int page) {
        if (!LevelSelectLayer::init(page)) {
            return false;
        }

        isUDashEnabled = false;
        emailsSent = 0;

        auto menu = CCMenu::create();
        addChild(menu);

        auto modLabel = CCLabelBMFont::create("Unemployment Dash", "bigFont.fnt");
        modLabel->setColor(ccc3(255, 0, 0));
        modLabel->setPosition(-215.f, 70.f);
        modLabel->setScale(0.3);
        menu->addChild(modLabel);

        auto modToggle = CCMenuItemExt::createTogglerWithStandardSprites(
            0.7f,
            [] (CCMenuItemToggler* sender) {
                if (!sender->isToggled()) {
                    isUDashEnabled = true;
                } else {
                    isUDashEnabled = false;
                }
            }
        );

        modToggle->setPosition(-215.f, 50.f);
        menu->addChild(modToggle);

        return true;
    }
};

class $modify(UDPlayerObject, PlayerObject) {

    struct Fields {
        CCLabelBMFont* counter = CCLabelBMFont::create("Emails sent: 0", "bigFont.fnt");
        std::string mailURL = Mod::get()->getSettingValue<std::string>("smtp-url-textbox");
        std::string mailSender = Mod::get()->getSettingValue<std::string>("email-account-textbox");
        std::string appPassword = Mod::get()->getSettingValue<std::string>("app-password-textbox");
        std::string mailRecipient = Mod::get()->getSettingValue<std::string>("email-recipient-textbox");
        bool safeMode = Mod::get()->getSettingValue<bool>("safe-mode-bool");
    };

    bool init(int player, int ship, GJBaseGameLayer* gameLayer, cocos2d::CCLayer* layer, bool playLayer){
        if(!PlayerObject::init(player, ship, gameLayer, layer, playLayer)) {
            return false;
        }
        
        if (isUDashEnabled) {
            auto winSize = CCDirector::get()->getWinSize();
            m_fields->counter->setColor(ccc3(255, 0, 0));
            m_fields->counter->setScale(0.7);
            m_fields->counter->setPosition({0, winSize.height / 8});
            m_fields->counter->setZOrder(999);
            this->addChild(m_fields->counter);
        }

        return true;
    }

    void playDeathEffect() {
        PlayerObject::playDeathEffect();

        if (isUDashEnabled) {

            emailsSent++;            
            if (!m_fields->safeMode){
                sendMail(m_fields->mailURL, m_fields->mailSender, m_fields->appPassword, m_fields->mailRecipient);
            }

            log::info("player died xd");
            UDPlayerObject::updateCounter();
        }
    }

    void updateCounter(){
        std::string counterString = "Emails sent: ";
        counterString = counterString.append(numToAbbreviatedString(emailsSent));
        char counterText[counterString.length()];

        int i = 0;
        while (i < counterString.length()){
            counterText[i] = counterString[i];
            i++;
        }

        m_fields->counter->setString(counterText);
    }
};

class $modify(PlayLayer) {
    // probably shouldn't get these twice but whatever
    struct Fields {
        std::string mailURL = Mod::get()->getSettingValue<std::string>("smtp-url-textbox");
        std::string mailSender = Mod::get()->getSettingValue<std::string>("email-account-textbox");
        std::string appPassword = Mod::get()->getSettingValue<std::string>("app-password-textbox");
        std::string mailRecipient = Mod::get()->getSettingValue<std::string>("email-recipient-textbox");
        bool safeMode = Mod::get()->getSettingValue<bool>("safe-mode-bool");
    };

    void pauseGame(bool unfocused){
            if (!isUDashEnabled) {
                PlayLayer::pauseGame(unfocused);
                return;
            }

            auto menu = CCMenu::create();
            addChild(menu);

            std::vector<int> annoyColour = getAnnoyColour();
            std::vector<float> annoyPos = getAnnoyPos();

            auto annoyText = CCLabelBMFont::create("Pausing not allowed. +1 Email", "bigFont.fnt");
            annoyText->setColor(ccc3(annoyColour[0], annoyColour[1], annoyColour[2]));
            annoyText->setPosition(annoyPos[0], annoyPos[1]);
            annoyText->setScale(1);
            menu->addChild(annoyText);

            if (!m_fields->safeMode){
                    sendMail(m_fields->mailURL, m_fields->mailSender, m_fields->appPassword, m_fields->mailRecipient);
            }

            emailsSent++;
            if (auto playLayer = PlayLayer::get()) {
                if (auto player1 = playLayer->m_player1) {
                    auto currentPlayer = static_cast<UDPlayerObject*>(player1);
                    currentPlayer->updateCounter();
                }
            }
    }
};

class $modify(EndLevelLayer) {
    void customSetup() {
        if (!isUDashEnabled) {
            EndLevelLayer::customSetup();
            return;
        } else {
            if (this->m_mainLayer) {
                this->m_mainLayer->removeAllChildren();
            }
            auto menu = CCMenu::create();
            addChild(menu);

            auto endTitle = CCLabelBMFont::create("Total Emails Sent: ", "bigFont.fnt");
            endTitle->setPosition(0.f, 25.f);
            endTitle->setScale(0.7);
            endTitle->setZOrder(999);
            menu->addChild(endTitle);

            std::string counterString = numToAbbreviatedString(emailsSent);
            char counterText[counterString.length()];

            int i = 0;
            while (i < counterString.length()){
                counterText[i] = counterString[i];
                i++;
            }

            auto endCount = CCLabelBMFont::create(counterText, "bigFont.fnt");
            endCount->setPosition(0.f, 0.f);
            endCount->setColor(ccc3(255,0,0));
            endCount->setZOrder(999);
            menu->addChild(endCount);
            
            auto endRank = CCLabelBMFont::create("Placeholder", "bigFont.fnt");
            if (emailsSent < 15) {
                endRank->setColor(ccc3(0, 255, 0));
                endRank->setString("Verdict: Win"); 
            } else if (emailsSent > 15 && emailsSent < 35) {
                endRank->setColor(ccc3(255, 255, 0));
                endRank->setString("Verdict: Draw");
            } else {
                endRank->setColor(ccc3(255, 0, 0));
                endRank->setString("Verdict: Lose");
            }
            endRank->setPosition(0.f, -25.f);
            endRank->setZOrder(999);
            menu->addChild(endRank);

            auto endSubtext = CCLabelBMFont::create("<Esc> to return to menu>", "bigFont.fnt");
            endSubtext->setColor(ccc3(200, 200, 200));
            endSubtext->setPosition(0.f, -45.f);
            endSubtext->setZOrder(999);
            endSubtext->setScale(0.5);
            menu->addChild(endSubtext);

        }
    }
};

static size_t read_cb(char *ptr, size_t size, size_t nmemb, void *userp){
    struct upload_status *upload_ctx = (struct upload_status *)userp;
    const char *data;
    size_t room = size * nmemb;
    size_t len;
 
    if((size == 0) || (nmemb == 0) || ((size * nmemb) < 1)) {
        return 0;
    }
 
    data = &payload_text[upload_ctx->bytes_read];
 
    len = strlen(data);
    if(room < len)
        len = room;
    memcpy(ptr, data, len);
    upload_ctx->bytes_read += len;
 
    return len;
}

void sendMail(std::string mailURL, std::string mailSender, std::string appPassword, std::string mailRecipient) {
    std::string emailText = getEmailText();

    std::string payloadString = "";
    payloadString = payloadString + "To: " + mailRecipient + "\r\n";
    payloadString = payloadString + "From: " + mailSender + "\r\n";
    payloadString = payloadString + "Subject: Please fire me!\r\n";
    payloadString = payloadString + emailText + "\r\n";

    int payloadLength;
    if (payloadString.length() >= 1024) {
        payloadLength = 1024;
    } else {
        payloadLength = payloadString.length();
    }

    for (int i = 0; i < payloadLength; i++) {
        payload_text[i] = payloadString[i];
    }

    CURL *curl;
 
    CURLcode result = curl_global_init(CURL_GLOBAL_ALL);
    if(result != CURLE_OK)
        return; //(int)result;
 
    curl = curl_easy_init();
    if(curl) {
        struct curl_slist *recipients = NULL;
        struct upload_status upload_ctx = { 0 };
 
        curl_easy_setopt(curl, CURLOPT_USERNAME, mailSender.c_str());
        curl_easy_setopt(curl, CURLOPT_PASSWORD, appPassword.c_str());
        curl_easy_setopt(curl, CURLOPT_URL, mailURL.c_str());
        curl_easy_setopt(curl, CURLOPT_MAIL_FROM, mailSender.c_str());
        recipients = curl_slist_append(recipients, mailRecipient.c_str());
        curl_easy_setopt(curl, CURLOPT_MAIL_RCPT, recipients);
        curl_easy_setopt(curl, CURLOPT_READFUNCTION, read_cb);
        curl_easy_setopt(curl, CURLOPT_READDATA, &upload_ctx);
        curl_easy_setopt(curl, CURLOPT_UPLOAD, 1L);
        curl_easy_setopt(curl, CURLOPT_VERBOSE, 1L);

        result = curl_easy_perform(curl);
 
        if(result != CURLE_OK)
            fprintf(stderr, "curl_easy_perform() failed: %s\n",
                curl_easy_strerror(result));
 
        curl_slist_free_all(recipients);
 
        curl_easy_cleanup(curl);
    }
 
    curl_global_cleanup();

    for (int i = 0; i < 1024; i++){
        payload_text[i] = 32;    
    }

    return;
    
}

std::string getEmailText(){
    // i know that you're not supposed to do this according to the geode sdk but idc
    std::ifstream mailContent("content.txt");
    std::vector<std::string> content;
    std::string currentLine;

    if (mailContent.is_open()) {
        while(getline(mailContent, currentLine)){
            content.push_back(currentLine);
        }
    } else {
        content.push_back(currentLine);
    }

    int contentLines = (content.size() - 1);

    if (contentLines != 0){
        std::random_device rd;
        std::mt19937 gen(rd());
        std::uniform_int_distribution<> distrib(0, contentLines);

        return content[distrib(gen)];
    }

    return "Please Fire ME!!!!!";
}

// generate a random rgb colour value
std::vector<int> getAnnoyColour(){
    std::vector<int> colour = {0, 0, 0};
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> distrib(0,255);

    for (int i = 0; i < 3; i++) {
        colour[i] = distrib(gen);
    }
    
    return colour;
}

// generate a random position for annoying text
std::vector<float> getAnnoyPos() {
    std::vector<int> intPos = {0, 0};
    std::vector<float> floatPos = {0.f, 0.f};
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> distrib(-200,200);

    intPos[0] = distrib(gen); intPos[1] = distrib(gen);
    floatPos[0] = static_cast<float>(intPos[0]);
    floatPos[1] = static_cast<float>(intPos[1]);

    return floatPos;
}
