#include <Geode/Geode.hpp>
#include <Geode/modify/EditorUI.hpp>
#include <vector>
#include <string>
#include <format>

using namespace geode::prelude;

struct DecoElement {
    int objectID;
    float offsetX;
    float offsetY;
    float rotation;
    float scaleX;
    float scaleY;
    int zLayer;
    int zOrder;
    int baseColorID;
    int detailColorID;
};

static std::vector<DecoElement> s_copiedStyle;

class $modify(StyleAutoDecoUI, EditorUI) {
    bool init(LevelEditorLayer* editorLayer) {
        if (!EditorUI::init(editorLayer)) return false;

        // Кнопка "Запомнить стиль"
        auto copySprite = CCSprite::createWithSpriteFrameName("GJ_copyBtn_001.png");
        copySprite->setScale(0.75f);
        auto copyBtn = CCMenuItemSpriteExtra::create(
            copySprite,
            this,
            menu_selector(StyleAutoDecoUI::onCopyStyle)
        );
        copyBtn->setID("copy-deco-style-btn"_spr);

        // Кнопка "Применить стиль"
        auto applySprite = CCSprite::createWithSpriteFrameName("GJ_paintBtn_001.png");
        applySprite->setScale(0.75f);
        auto applyBtn = CCMenuItemSpriteExtra::create(
            applySprite,
            this,
            menu_selector(StyleAutoDecoUI::onApplyStyle)
        );
        applyBtn->setID("apply-deco-style-btn"_spr);

        if (auto menu = this->getChildByID("editor-buttons-menu")) {
            menu->addChild(copyBtn);
            menu->addChild(applyBtn);
            menu->updateLayout();
        }

        return true;
    }

    void onCopyStyle(CCObject*) {
        auto selectedObjs = this->getSelectedObjects();
        if (!selectedObjs || selectedObjs->count() == 0) {
            FLAlertLayer::create("Ошибка", "Выделите задекорированный блок-образец!", "ОК")->show();
            return;
        }

        s_copiedStyle.clear();
        CCPoint center = this->getGroupCenter(selectedObjs, false);

        for (auto* obj : CCArrayExt<GameObject*>(selectedObjs)) {
            DecoElement elem;
            elem.objectID = obj->m_objectID;
            elem.offsetX = obj->getPositionX() - center.x;
            elem.offsetY = obj->getPositionY() - center.y;
            elem.rotation = obj->getRotation();
            elem.scaleX = obj->getScaleX();
            elem.scaleY = obj->getScaleY();
            elem.zLayer = static_cast<int>(obj->m_zLayer);
            elem.zOrder = obj->m_zOrder;

            elem.baseColorID = obj->m_baseColor ? obj->m_baseColor->m_colorID : 0;
            elem.detailColorID = obj->m_detailColor ? obj->m_detailColor->m_colorID : 0;

            s_copiedStyle.push_back(elem);
        }

        Notification::create(
            std::format("Стиль скопирован ({} элементов)", s_copiedStyle.size()),
            NotificationIcon::Info
        )->show();
    }

    void onApplyStyle(CCObject*) {
        if (s_copiedStyle.empty()) {
            FLAlertLayer::create("Ошибка", "Сначала скопируйте стиль с готового блока!", "ОК")->show();
            return;
        }

        auto targetObjs = this->getSelectedObjects();
        if (!targetObjs || targetObjs->count() == 0) {
            FLAlertLayer::create("Ошибка", "Выделите пустые блоки для декорирования!", "ОК")->show();
            return;
        }

        std::string levelString;
        int blocksDecorated = 0;

        for (auto* target : CCArrayExt<GameObject*>(targetObjs)) {
            CCPoint targetPos = target->getPosition();

            for (const auto& elem : s_copiedStyle) {
                float newX = targetPos.x + elem.offsetX;
                float newY = targetPos.y + elem.offsetY;

                levelString += std::format(
                    "1,{},2,{},3,{},6,{},21,{},22,{},24,{},25,{},128,{},129,{};",
                    elem.objectID,
                    newX,
                    newY,
                    elem.rotation,
                    elem.baseColorID,
                    elem.detailColorID,
                    elem.zLayer,
                    elem.zOrder,
                    elem.scaleX,
                    elem.scaleY
                );
            }
            blocksDecorated++;
        }

        if (!levelString.empty()) {
            this->onDeleteSelected(nullptr);
            this->pasteObjects(levelString, false, false);
            this->updateButtons();

            Notification::create(
                std::format("Задекорировано блоков: {}", blocksDecorated),
                NotificationIcon::Success
            )->show();
        }
    }
};
