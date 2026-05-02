#include "UIEncoderComponent.h"
#include "UIRectBox.h"

// --- Constructeur ---
UIEncoderComponent::UIEncoderComponent(const UIRect& rect_)
    : rect(rect_), enabled(true), dirty(true), focused(false) {}

// --- Rendu ---
void UIEncoderComponent::draw(TFT_eSPI& tft, bool force) {
    if (!dirty && !force) {
        return;
    }
    drawInternal(tft, force);
    dirty = false;
}

// --- Gestion des événements de l'encodeur (implémentations vides par défaut) ---
void UIEncoderComponent::handleEncoder(int increment) {
    // Les classes dérivées (ex: UIListBox) surchargeront cette méthode
    // pour faire défiler la sélection, changer une valeur, etc.
}

void UIEncoderComponent::handleClick() {
    // Les classes dérivées (ex: UIButton, UICheckBox) surchargeront cette méthode
    // pour déclencher une action.
}

void UIEncoderComponent::handleLongPress() {
    // Les classes dérivées surchargeront cette méthode pour des actions alternatives.
}


// --- Gestion du Focus ---
void UIEncoderComponent::setFocus(bool focus_state) {
    if (focused == focus_state) return;
    focused = focus_state;
    dirty = true; // Marquer pour redessin (par exemple, pour afficher une bordure de focus)
}

bool UIEncoderComponent::isFocused() const {
    return focused;
}

// --- Géométrie et État ---
bool UIEncoderComponent::contains(int tx, int ty) const {
    if (!enabled) return false;
    return tx >= rect.x && tx < (rect.x + rect.w) && ty >= rect.y && ty < (rect.y + rect.h);
}

bool UIEncoderComponent::intersects(const UIRect& other) const {
    return UIRectBox::intersects(this->rect, other);
}

void UIEncoderComponent::setEnabled(bool state) {
    if (enabled == state) return;
    enabled = state;
    if (!enabled && focused) {
        setFocus(false); // Un composant désactivé ne peut pas avoir le focus
    }
    dirty = true;
}

bool UIEncoderComponent::isEnabled() const {
    return enabled;
}

void UIEncoderComponent::enable() {
    setEnabled(true);
}

void UIEncoderComponent::disable() {
    setEnabled(false);
}

void UIEncoderComponent::setDirty(bool state) {
    dirty = state;
}

bool UIEncoderComponent::isDirty() const {
    return dirty;
}

int UIEncoderComponent::getWidth() const {
    return rect.w;
}

int UIEncoderComponent::getHeight() const {
    return rect.h;
}

const UIRect& UIEncoderComponent::getRect() const {
    return rect;
}

void UIEncoderComponent::setRect(const UIRect& newRect) {
    if (rect.x == newRect.x && rect.y == newRect.y && rect.w == newRect.w && rect.h == newRect.h) {
        return;
    }
    rect = newRect;
    setDirty(true);
}

void UIEncoderComponent::setPosition(int x, int y) {
    if (rect.x == x && rect.y == y) {
        return;
    }
    rect.x = x;
    rect.y = y;
    setDirty(true);
}

UIRect UIEncoderComponent::getExpandedBoundingBox(TFT_eSPI& tft) const {
    return rect;
}
