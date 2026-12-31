#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <algorithm>
#include <cstdio>
#include <utility>
#include <vector>

using namespace geode::prelude;

class $modify(ResumeCountdownPauseLayer, PauseLayer) {
    struct Fields {
        CCLabelBMFont* m_label = nullptr;
        CCObject* m_resumeSender = nullptr;
        std::vector<std::pair<CCNode*, bool>> m_savedVisibility;
        float m_remaining = 0.f;
        bool m_countingDown = false;
        bool m_finished = false;
    };

    void hideOtherChildren(CCNode* keepVisible) {
        m_fields->m_savedVisibility.clear();
        auto* children = this->getChildren();
        if (!children) {
            return;
        }

        CCObject* obj = nullptr;
        CCARRAY_FOREACH(children, obj) {
            auto* child = typeinfo_cast<CCNode*>(obj);
            if (!child || child == keepVisible) {
                continue;
            }
            m_fields->m_savedVisibility.emplace_back(child, child->isVisible());
            child->setVisible(false);
        }
    }

    void restoreOtherChildren() {
        for (auto& [child, wasVisible] : m_fields->m_savedVisibility) {
            if (child) {
                child->setVisible(wasVisible);
            }
        }
        m_fields->m_savedVisibility.clear();
    }

    void onResume(CCObject* sender) {
        if (m_fields->m_finished) {
            PauseLayer::onResume(sender);
            return;
        }

        if (m_fields->m_countingDown) {
            return;
        }

        float configured = Mod::get()->getSettingValue<double>("countdown-seconds");
        float duration = std::clamp(configured, 1.0f, 3.0f);

        if (duration <= 0.f) {
            m_fields->m_finished = true;
            PauseLayer::onResume(sender);
            return;
        }

        m_fields->m_countingDown = true;
        m_fields->m_finished = false;
        m_fields->m_resumeSender = sender;
        m_fields->m_remaining = duration;

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        char buf[32];
        std::snprintf(buf, sizeof(buf), "%.1f", m_fields->m_remaining);

        if (!m_fields->m_label) {
            auto label = CCLabelBMFont::create(buf, "goldFont.fnt");
            label->setScale(1.15f);
            label->setPosition({winSize.width / 2.f, winSize.height / 2.f});
            label->setID("resume-countdown-label"_spr);
            this->addChild(label, 100);
            m_fields->m_label = label;
        } else {
            m_fields->m_label->setFntFile("goldFont.fnt");
            m_fields->m_label->setString(buf);
            m_fields->m_label->setVisible(true);
        }

        hideOtherChildren(m_fields->m_label);
        this->schedule(schedule_selector(ResumeCountdownPauseLayer::tickResumeCountdown));
    }

    void tickResumeCountdown(float dt) {
        if (!m_fields->m_countingDown || m_fields->m_finished) {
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

        this->unschedule(schedule_selector(ResumeCountdownPauseLayer::tickResumeCountdown));
        m_fields->m_countingDown = false;
        m_fields->m_finished = true;

        if (m_fields->m_label) {
            m_fields->m_label->setVisible(false);
        }

        CCObject* sender = m_fields->m_resumeSender ? m_fields->m_resumeSender : this;
        PauseLayer::onResume(sender);
    }
};
