#include <Geode/Geode.hpp>
#include <Geode/modify/GameManager.hpp>
#include <Geode/modify/SelectArtLayer.hpp>
#include <Geode/modify/CCTextureCache.hpp>

using namespace geode::prelude;

class $modify(MySelectArtLayer, SelectArtLayer) {
    struct Fields {
        int m_page = 0;
        int m_maxArt = 0;
        int m_startArt = 1;
        int m_itemsPerPage = 18;
        CCMenu* m_artMenu = nullptr;
        CCMenuItemSpriteExtra* m_prevBtn = nullptr;
        CCMenuItemSpriteExtra* m_nextBtn = nullptr;
        CCLabelBMFont* m_pageLabel = nullptr;
    };

    bool init(SelectArtType type, int index) {
        // Initialize base FLAlertLayer directly to skip building the vanilla art grid
        if (!FLAlertLayer::init(150)) {
            return false;
        }

        auto fields = m_fields.self();
        m_type = type;
        if (index != -1) {
            m_art = index;
        }

        // 1. Configure custom limits and starting indices (BG: 191, Ground: 42, MG: 6)
        if (type == SelectArtType::Background) {
            m_art = std::max(1, m_art);
            fields->m_startArt = 1;
            fields->m_maxArt = 191;
            fields->m_itemsPerPage = 18; // 6x3 grid
        } else if (type == SelectArtType::Ground) {
            m_art = std::max(1, m_art);
            fields->m_startArt = 1;
            fields->m_maxArt = 42;
            fields->m_itemsPerPage = 15; // 5x3 grid
        } else if (type == SelectArtType::Middleground) {
            m_art = std::max(0, m_art);
            fields->m_startArt = 0; // MG includes 0 ("None") through 6
            fields->m_maxArt = 6;
            fields->m_itemsPerPage = 7;
        } else {
            m_art = std::max(0, m_art);
            fields->m_startArt = 0;
            fields->m_maxArt = 11;
            fields->m_itemsPerPage = 12;
        }

        int offset = std::max(0, m_art - fields->m_startArt);
        fields->m_page = offset / fields->m_itemsPerPage;

        auto winSize = CCDirector::sharedDirector()->getWinSize();

        // 2. Build popup background & main menu (from decompiled SelectArtLayer)
        float layerHeight = (m_type == SelectArtType::Background) ? 300.f
                          : (m_type == SelectArtType::Ground) ? 260.f : 240.f;

        auto bg = CCScale9Sprite::create("GJ_square01.png", {0, 0, 80, 80});
        bg->setContentSize({380.f, layerHeight});
        bg->setPosition(winSize / 2);
        m_mainLayer->addChild(bg, -1);

        auto titleText = (m_type == SelectArtType::Background) ? "Select Background"
                       : (m_type == SelectArtType::Ground) ? "Select Ground"
                       : (m_type == SelectArtType::Middleground) ? "Select Middleground"
                       : "Select Art";
        auto title = CCLabelBMFont::create(titleText, "bigFont.fnt");
        title->setScale(0.75f);
        title->setPosition({winSize.width * 0.5f, winSize.height * 0.5f + layerHeight * 0.5f - 20.f});
        m_mainLayer->addChild(title);

        m_artSprites = CCArray::create();
        m_artSprites->retain();

        m_buttonMenu = CCMenu::create();
        m_mainLayer->addChild(m_buttonMenu, 10);

        // OK Button
        auto okBtn = ButtonSprite::create("OK", 0, 0, 0.8f, true, "goldFont.fnt", "GJ_button_01.png", 30.f);
        auto okItem = CCMenuItemSpriteExtra::create(okBtn, this, menu_selector(SelectArtLayer::onClose));
        okItem->setPosition(m_buttonMenu->convertToNodeSpace({
            winSize.width * 0.5f,
            winSize.height * 0.5f - layerHeight * 0.5f + 25.f
        }));
        m_buttonMenu->addChild(okItem);

        // 3. Preserve vanilla Ground Line Selector (1, 2, 3)
        if (m_type == SelectArtType::Ground) {
            m_lineSprites = CCArray::create();
            m_lineSprites->retain();

            auto lineLabel = CCLabelBMFont::create("Line:", "bigFont.fnt");
            lineLabel->setScale(0.55f);
            lineLabel->setPosition({winSize.width * 0.5f + 135.f, winSize.height * 0.5f - 55.f});
            m_mainLayer->addChild(lineLabel);

            for (int i = 1; i <= 3; ++i) {
                auto lineSpr = ButtonSprite::create(
                    std::to_string(i).c_str(), 0, 0, 0.4f, true, "bigFont.fnt", "GJ_button_04.png", 20.f
                );
                auto lineItem = CCMenuItemSpriteExtra::create(
                    lineSpr, this, menu_selector(SelectArtLayer::onSelectCustom)
                );
                lineItem->setTag(i);
                m_lineSprites->addObject(lineSpr);

                float offsetX = (i == 2) ? 23.f : -23.f;
                float offsetY = (i == 3) ? -48.f : -23.f;
                lineItem->setPosition(m_buttonMenu->convertToNodeSpace(
                    lineLabel->getPosition() + CCPoint(offsetX, offsetY)
                ));
                m_buttonMenu->addChild(lineItem);
            }
            this->onSelectCustom(nullptr);
        }

        // 4. Create Paged Art Menu & Navigation Arrows
        fields->m_artMenu = CCMenu::create();
        fields->m_artMenu->setPosition(winSize / 2);
        fields->m_artMenu->setID("paged-art-menu"_spr);
        m_mainLayer->addChild(fields->m_artMenu, 10);

        auto navMenu = CCMenu::create();
        navMenu->setPosition(winSize / 2);
        navMenu->setID("page-nav-menu"_spr);
        m_mainLayer->addChild(navMenu, 11);

        auto prevSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        prevSpr->setScale(0.8f);
        fields->m_prevBtn = CCMenuItemSpriteExtra::create(
            prevSpr, this, menu_selector(MySelectArtLayer::onPageLeft)
        );
        fields->m_prevBtn->setPosition({-210.f, 0.f});
        navMenu->addChild(fields->m_prevBtn);

        auto nextSpr = CCSprite::createWithSpriteFrameName("GJ_arrow_01_001.png");
        nextSpr->setFlipX(true);
        nextSpr->setScale(0.8f);
        fields->m_nextBtn = CCMenuItemSpriteExtra::create(
            nextSpr, this, menu_selector(MySelectArtLayer::onPageRight)
        );
        fields->m_nextBtn->setPosition({210.f, 0.f});
        navMenu->addChild(fields->m_nextBtn);

        fields->m_pageLabel = CCLabelBMFont::create("", "goldFont.fnt");
        fields->m_pageLabel->setScale(0.5f);
        fields->m_pageLabel->setPosition({winSize.width * 0.5f, winSize.height * 0.5f + layerHeight * 0.5f - 40.f});
        m_mainLayer->addChild(fields->m_pageLabel, 11);

        m_noElasticity = true;
        this->loadPage(fields->m_page);
        return true;
    }

    void loadPage(int page) {
        auto fields = m_fields.self();
        int totalItems = (fields->m_maxArt - fields->m_startArt) + 1;
        int totalPages = (totalItems + fields->m_itemsPerPage - 1) / fields->m_itemsPerPage;
        fields->m_page = std::clamp(page, 0, std::max(0, totalPages - 1));

        fields->m_artMenu->removeAllChildrenWithCleanup(true);
        m_artSprites->removeAllObjects();

        int startId = fields->m_startArt + fields->m_page * fields->m_itemsPerPage;
        int endId = std::min(startId + fields->m_itemsPerPage - 1, fields->m_maxArt);

        int cols = (m_type == SelectArtType::Background) ? 6 : 5;
        float spacingX = (m_type == SelectArtType::Background) ? 55.f : 65.f;
        float spacingY = 55.f;
        float iconScale = (m_type == SelectArtType::Background) ? 0.65f
                        : (m_type == SelectArtType::Ground) ? 0.8f : 0.7f;

        int idx = 0;
        for (int id = startId; id <= endId; ++id) {
            auto spr = createArtPreview(m_type, id);
            spr->setScale(iconScale);
            m_artSprites->addObject(spr);

            auto btn = CCMenuItemSpriteExtra::create(
                spr, this, menu_selector(MySelectArtLayer::onCustomSelectArt)
            );
            btn->setTag(id);

            int row = idx / cols;
            int col = idx % cols;
            float x = (col - (cols - 1) / 2.0f) * spacingX;
            float y = (1.0f - row) * spacingY + 10.f;
            btn->setPosition({x, y});

            // Match vanilla selection tinting
            spr->setColor((id == m_art) ? ccc3(255, 255, 255) : ccc3(125, 125, 125));

            fields->m_artMenu->addChild(btn);
            idx++;
        }

        fields->m_prevBtn->setVisible(fields->m_page > 0);
        fields->m_nextBtn->setVisible(fields->m_page < totalPages - 1);
        fields->m_pageLabel->setString(
            fmt::format("Page {} / {}", fields->m_page + 1, totalPages).c_str()
        );
    }

    CCSprite* createArtPreview(SelectArtType type, int id) {
        std::string frameName;
        if (type == SelectArtType::Background) {
            frameName = fmt::format("bgIcon_{:02}_001.png", id);
        } else if (type == SelectArtType::Ground) {
            frameName = fmt::format("gIcon_{:02}_001.png", id);
        } else if (type == SelectArtType::Middleground) {
            frameName = fmt::format("mgIcon_{:02}_001.png", id);
        } else {
            int key = EditorUI::smartTypeForKey(id);
            frameName = ObjectToolbox::sharedState()->intKeyToFrame(key);
        }

        auto spr = CCSprite::createWithSpriteFrameName(frameName.c_str());
        if (!spr) {
            spr = CCSprite::createWithSpriteFrameName("GJ_button_04.png");
            auto lbl = CCLabelBMFont::create(std::to_string(id).c_str(), "bigFont.fnt");
            lbl->setScale(0.5f);
            lbl->setPosition(spr->getContentSize() / 2);
            spr->addChild(lbl);
        }
        return spr;
    }

    void onCustomSelectArt(CCObject* sender) {
        m_art = sender->getTag();
        this->loadPage(m_fields->m_page);
    }

    void onPageLeft(CCObject*) {
        this->loadPage(m_fields->m_page - 1);
    }

    void onPageRight(CCObject*) {
        this->loadPage(m_fields->m_page + 1);
    }
};