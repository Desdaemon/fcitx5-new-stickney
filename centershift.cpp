// New Stickney's Space center shift and ' convert key, for Anthy's kana table, which
// takes ' as its center shift and converts with Space.
#include <fcitx-utils/handlertable.h>
#include <fcitx-utils/key.h>
#include <fcitx-utils/keysym.h>
#include <fcitx-utils/textformatflags.h>
#include <fcitx-utils/trackableobject.h>
#include <fcitx/addonfactory.h>
#include <fcitx/addoninstance.h>
#include <fcitx/addonmanager.h>
#include <fcitx/event.h>
#include <fcitx/inputcontext.h>
#include <fcitx/inputmethodengine.h>
#include <fcitx/inputmethodentry.h>
#include <fcitx/inputpanel.h>
#include <fcitx/instance.h>
#include <fcitx/text.h>
#include <fcitx/userinterface.h>
#include <memory>
#include <string>
#include <vector>

namespace {

constexpr fcitx::KeyStates commandModifiers{
    fcitx::KeyState::Shift, fcitx::KeyState::Ctrl, fcitx::KeyState::Alt,
    fcitx::KeyState::Super};

bool isAnthyKanaMode(fcitx::Instance *instance, fcitx::InputContext *ic) {
    if (instance->inputMethod(ic) != "anthy") {
        return false;
    }
    const std::string label = instance->inputMethodEngine(ic)->subModeLabel(
        *instance->inputMethodEntry(ic), *ic);
    return label == "あ" || label == "ア" || label == "ｱ";
}

// Anthy draws its reading into the client preedit when the client supports one.
bool usesClientPreedit(fcitx::InputContext *ic) {
    return ic->capabilityFlags().test(fcitx::CapabilityFlag::Preedit);
}

void showPreedit(fcitx::InputContext *ic, const fcitx::Text &preedit) {
    if (usesClientPreedit(ic)) {
        ic->inputPanel().setClientPreedit(preedit);
    } else {
        ic->inputPanel().setPreedit(preedit);
    }
    ic->updatePreedit();
    ic->updateUserInterface(fcitx::UserInterfaceComponent::InputPanel);
}

class CenterShift : public fcitx::AddonInstance {
public:
    explicit CenterShift(fcitx::Instance *instance) : instance_(instance) {
        eventWatchers_.push_back(instance->watchEvent(
            fcitx::EventType::InputContextKeyEvent,
            fcitx::EventWatcherPhase::PreInputMethod,
            [this](fcitx::Event &event) {
                routeKeyEvent(static_cast<fcitx::KeyEvent &>(event));
            }));
        for (auto type : {fcitx::EventType::InputContextFocusOut,
                          fcitx::EventType::InputContextReset}) {
            eventWatchers_.push_back(instance->watchEvent(
                type, fcitx::EventWatcherPhase::PreInputMethod,
                [this](fcitx::Event &) {
                    centerShiftedContext_.unwatch();
                    spaceHeld_ = false;
                }));
        }
    }

private:
    // Center shift reaches Anthy as ' sent just before the shifted key, so Anthy never
    // shows a lone '; ＿ marks it, as in ibus-hiragana. A Space tap shifts the next key,
    // and holding Space shifts every key until release.
    void routeKeyEvent(fcitx::KeyEvent &keyEvent) {
        auto *ic = keyEvent.inputContext();
        const fcitx::Key key = keyEvent.rawKey();
        if (sendingToAnthy_ || (key.states() & commandModifiers) ||
            !isAnthyKanaMode(instance_, ic)) {
            return;
        }
        const bool centerShifted = centerShiftedContext_.get() == ic;

        if (key.sym() == FcitxKey_space) {
            keyEvent.filterAndAccept();
            routeSpace(ic, keyEvent.isRelease(), centerShifted);
            return;
        }
        if (keyEvent.isRelease()) {
            return;
        }

        // Judged on the sym alone: lock states such as NumLock make Key::isSimple() false.
        const bool shiftable = key.sym() != FcitxKey_apostrophe &&
                               fcitx::Key(key.sym()).isSimple();
        if (centerShifted && shiftable && spaceHeld_) {
            keyEvent.filterAndAccept();
            keyTypedWhileSpaceHeld_ = true;
            sendToAnthy(ic, fcitx::Key(FcitxKey_apostrophe));
            sendToAnthy(ic, key);
            markCenterShift(ic);
            return;
        }
        if (centerShifted && shiftable) {
            centerShiftedContext_.unwatch();
            sendToAnthy(ic, fcitx::Key(FcitxKey_apostrophe));
            return;
        }
        if (centerShifted) {
            endCenterShift(ic);
        }
        if (key.sym() == FcitxKey_apostrophe) {
            keyEvent.setRawKey(
                fcitx::Key(FcitxKey_space, key.states(), key.code()));
        }
    }

    void routeSpace(fcitx::InputContext *ic, bool isRelease, bool centerShifted) {
        if (isRelease) {
            spaceHeld_ = false;
            if (keyTypedWhileSpaceHeld_ && centerShifted) {
                endCenterShift(ic);
            }
            return;
        }
        if (spaceHeld_) {
            return;
        }
        spaceHeld_ = true;
        keyTypedWhileSpaceHeld_ = false;
        if (!centerShifted) {
            centerShiftedContext_ = ic->watch();
            markCenterShift(ic);
            return;
        }
        centerShiftedContext_.unwatch();
        sendToAnthy(ic, fcitx::Key(FcitxKey_apostrophe));
        sendToAnthy(ic, fcitx::Key(FcitxKey_apostrophe));
    }

    void markCenterShift(fcitx::InputContext *ic) {
        unmarkedPreedit_ = usesClientPreedit(ic)
                               ? ic->inputPanel().clientPreedit()
                               : ic->inputPanel().preedit();
        fcitx::Text marked = unmarkedPreedit_;
        marked.append("＿", fcitx::TextFormatFlag::Underline);
        marked.setCursor(static_cast<int>(marked.textLength()));
        showPreedit(ic, marked);
    }

    void endCenterShift(fcitx::InputContext *ic) {
        centerShiftedContext_.unwatch();
        showPreedit(ic, unmarkedPreedit_);
    }

    void sendToAnthy(fcitx::InputContext *ic, const fcitx::Key &key) {
        sendingToAnthy_ = true;
        fcitx::KeyEvent press(ic, key);
        ic->keyEvent(press);
        sendingToAnthy_ = false;
    }

    fcitx::Instance *instance_;
    fcitx::TrackableObjectReference<fcitx::InputContext> centerShiftedContext_;
    fcitx::Text unmarkedPreedit_;
    bool spaceHeld_ = false;
    bool keyTypedWhileSpaceHeld_ = false;
    bool sendingToAnthy_ = false;
    std::vector<std::unique_ptr<fcitx::HandlerTableEntry<fcitx::EventHandler>>>
        eventWatchers_;
};

class CenterShiftFactory : public fcitx::AddonFactory {
    fcitx::AddonInstance *create(fcitx::AddonManager *manager) override {
        return new CenterShift(manager->instance());
    }
};

} // namespace

FCITX_ADDON_FACTORY_V2(newstickney, CenterShiftFactory);
