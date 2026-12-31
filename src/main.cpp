#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <algorithm>
#include <cstdio>

using namespace geode::prelude;

class $modify(ResumeCountdownPauseLayer, PauseLayer) {
    struct Fields {
        CCLabelBMFont* m_label = nullptr;
        float m_remaining = 0.f;
        bool m_countingDown = false;
    };

    void onResume(CCObject* sender) {
        if (m_fields->m_countingDown) {
            return;
        }

        float configured = Mod::get()->getSettingValue<double>("countdown-seconds");
        float duration = std::clamp(configured, 1.0f, 3.0f);

        // If set to 0 or somehow bypassed, unpause immediately
        if (duration <= 0.f) {
            PauseLayer::onResume(sender);
            return;
        }

        m_fields->m_countingDown = true;
        m_fields->m_remaining = duration;

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.1f", m_fields->m_remaining);

        if (!m_fields->m_label) {
            auto label = CCLabelBMFont::create(buf, "bigFont.fnt");
            label->setScale(0.9f);
            label->setPosition({winSize.width / 2.f, winSize.height / 2.f + 50.f});
            label->setID("resume-countdown-label"_spr);
            this->addChild(label, 50);
            m_fields->m_label = label;
        } else {
            m_fields->m_label->setString(buf);
            m_fields->m_label->setVisible(true);
        }

        this->schedule(schedule_selector(ResumeCountdownPauseLayer::tickResumeCountdown));
    }

    void tickResumeCountdown(float dt) {
        if (!m_fields->m_countingDown) {
            this->unschedule(schedule_selector(ResumeCountdownPauseLayer::tickResumeCountdown));
            return;
        }

        m_fields->m_remaining = std::max(0.f, m_fields->m_remaining - dt);

        if (m_fields->m_remaining > 0.f) {
            if (m_fields->m_label) {
                char buf[32];
                std::snprintf(buf, sizeof(buf), "%.1f", m_fields->m_remaining);
                m_fields->m_label->setString(buf);
            }
            return;
        }

        // Countdown finished: stop ticking, hide label, and actually unpause
        this->unschedule(schedule_selector(ResumeCountdownPauseLayer::tickResumeCountdown));
        m_fields->m_countingDown = false;

        if (m_fields->m_label) {
            m_fields->m_label->setVisible(false);
        }

        PauseLayer::onResume(this);
    }
};
