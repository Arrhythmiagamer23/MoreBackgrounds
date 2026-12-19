#include <Geode/Geode.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/CCTextureCache.hpp>

using namespace geode::prelude;

class $modify(MyBaseGameLayer, GJBaseGameLayer) {
    void createBackground(int background) {
        if (m_background && m_background->getTag() == background) return;
        if (m_background) this->removeBackground();
        if (background > 191) background = 191;

        bool useMirroredWrap = true;
        if (background > 51) {
            if (static_cast<unsigned int>(background - 53) <= 6) {
                useMirroredWrap = false;
            }
        } else if (background >= 40 || background == 35 || background == 37 || background == 16) {
            useMirroredWrap = false;
        }

        auto gm = GameManager::get();
        const char* bgTextureName = gm->getBGTexture(background);
        m_background = CCSprite::create(bgTextureName);
        m_background->setTag(background);

        ccTexParams texParams {
            GL_LINEAR,
            GL_LINEAR,
            GL_CLAMP_TO_EDGE,
            static_cast<GLuint>(useMirroredWrap ? GL_MIRRORED_REPEAT : GL_CLAMP_TO_EDGE)
        };
        m_background->getTexture()->setTexParameters(&texParams);

        m_objectParent->addChild(m_background, -60);
        m_background->setAnchorPoint({0.0f, 0.0f});
        m_background->setScale(AppDelegate::get()->bgScale());
        m_background->setBlendFunc({GL_ONE, GL_ZERO});
        m_background->setColor({40, 125, 255});

        m_gameState.m_unkFloat10 = m_background->getTextureRect().size.width * m_background->getScale();
    }

    void createGroundLayer(int ground, int line) {
        if (m_groundLayer) this->removeGroundLayer();
        if (ground >= 42) ground = 42;

        m_groundLayer = GJGroundLayer::create(ground, line);
        m_groundLayer->setTag(ground);
        m_objectParent->addChild(m_groundLayer, 40);

        m_groundLayer2 = GJGroundLayer::create(ground, line);
        m_objectParent->addChild(m_groundLayer2, 40);
        m_groundLayer2->setScaleY(-1.0f);
    }

    void createMiddleground(int middleground) {
        if (m_middleground) this->removeMiddleground();
        if (middleground > 0) {
            if (middleground >= 6) middleground = 6;
            m_middleground = GJMGLayer::create(middleground);
            m_middleground->setTag(middleground);
            m_objectParent->addChild(m_middleground, -39);
        }
    }
};