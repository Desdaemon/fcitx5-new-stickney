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
                [this](fcitx::Event &) { centerShiftedContext_.unwatch(); }));
        }
    }

private:
    // A Space tap is held back until the next key, then reaches Anthy as ' with that key,
    // so Anthy never shows a lone ' in the preedit; ＿ marks the wait, as in ibus-hiragana.
    void routeKeyEvent(fcitx::KeyEvent &keyEvent) {
        auto *ic = keyEvent.inputContext();
        const fcitx::Key key = keyEvent.rawKey();
        if (sendingCenterShift_ || (key.states() & commandModifiers) ||
            !isAnthyKanaMode(instance_, ic)) {
            return;
        }
        const bool centerShifted = centerShiftedContext_.get() == ic;

        if (key.sym() == FcitxKey_space) {
            keyEvent.filterAndAccept();
            if (keyEvent.isRelease()) {
                spaceHeld_ = false;
                return;
            }
            if (spaceHeld_) {
                return;
            }
            spaceHeld_ = true;
            if (!centerShifted) {
                startCenterShift(ic);
                return;
            }
            centerShiftedContext_.unwatch();
            sendCenterShift(ic);
            sendCenterShift(ic);
            return;
        }
        if (keyEvent.isRelease()) {
            return;
        }

        if (centerShifted) {
            centerShiftedContext_.unwatch();
            // Judged on the sym alone: lock states such as NumLock make Key::isSimple() false.
            if (key.sym() != FcitxKey_apostrophe &&
                fcitx::Key(key.sym()).isSimple()) {
                sendCenterShift(ic);
                return;
            }
            showPreedit(ic, unmarkedPreedit_);
        }
        if (key.sym() == FcitxKey_apostrophe) {
            keyEvent.setRawKey(
                fcitx::Key(FcitxKey_space, key.states(), key.code()));
        }
    }

    void startCenterShift(fcitx::InputContext *ic) {
        centerShiftedContext_ = ic->watch();
        unmarkedPreedit_ = usesClientPreedit(ic)
                               ? ic->inputPanel().clientPreedit()
                               : ic->inputPanel().preedit();
        fcitx::Text marked = unmarkedPreedit_;
        marked.append("＿", fcitx::TextFormatFlag::Underline);
        marked.setCursor(static_cast<int>(marked.textLength()));
        showPreedit(ic, marked);
    }

    void sendCenterShift(fcitx::InputContext *ic) {
        sendingCenterShift_ = true;
        fcitx::KeyEvent apostrophe(ic, fcitx::Key(FcitxKey_apostrophe));
        ic->keyEvent(apostrophe);
        sendingCenterShift_ = false;
    }

    fcitx::Instance *instance_;
    fcitx::TrackableObjectReference<fcitx::InputContext> centerShiftedContext_;
    fcitx::Text unmarkedPreedit_;
    bool spaceHeld_ = false;
    bool sendingCenterShift_ = false;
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
