# Documentation : UIEncoderComponent

## Vue d'ensemble

`UIEncoderComponent` est une classe de base C++ **abstraite** conçue pour servir de fondation à tous les éléments d'une interface utilisateur (UI) contrôlée par un **encodeur rotatif** et son bouton pressoir, plutôt que par un écran tactile.

Elle remplace le modèle d'interaction directe (toucher un point précis) par un modèle basé sur le **focus**. Dans cette approche, un seul composant est "actif" à la fois — il a le focus — et c'est ce composant qui reçoit et traite les actions de l'utilisateur (rotation de l'encodeur, clics).

Cette classe est destinée à être héritée par des composants concrets comme des boutons (`UIButton`), des listes (`UIListBox`), des cases à cocher (`UICheckBox`), etc.

---

## Concepts Clés

### 1. Le Modèle de Focus

- **Un seul focus à la fois** : dans une interface donnée, un seul `UIEncoderComponent` peut avoir le focus.
- **Réception des événements** : seul le composant ayant le focus réagit aux événements de l'encodeur (`handleEncoder`, `handleClick`).
- **Indication visuelle** : le composant qui a le focus doit se dessiner différemment (bordure plus épaisse, couleur différente) pour indiquer à l'utilisateur où il se trouve. La méthode `setFocus()` marque le composant comme "dirty", déclenchant un redessin automatique.

Un gestionnaire d'interface (`UIEncoderManager`) est responsable de déplacer le focus d'un composant à un autre.

### 2. Le Dirty Flag (indicateur de "salissure")

Pour économiser les ressources CPU et éviter de redessiner l'écran entier à chaque boucle, chaque composant possède un indicateur booléen `dirty`.

- `dirty = true` → "mon apparence a changé, je dois être redessiné"
- `dirty = false` → "je suis à jour, pas besoin de me redessiner"

La méthode `draw()` ne fait rien si `dirty` est `false` (sauf si `force = true`). Après le redessin, elle remet `dirty` à `false`.

**Règle d'or** : appelez `setDirty(true)` dans chaque setter qui modifie l'apparence du composant.

### 3. Le Cycle de Vie d'un Composant

```
Création (constructeur)
    │
    ▼
Ajout au UIEncoderManager
    │
    ▼
Réception d'un événement (handleEncoder / handleClick / ...)
    │
    ▼
Mise à jour de l'état interne → setDirty(true)
    │
    ▼
draw() appelé dans la boucle → dirty == true → drawInternal()
    │
    ▼
dirty = false  (jusqu'au prochain changement d'état)
```

---

## Définition de la Classe

```cpp
class UIEncoderComponent {
public:
    UIEncoderComponent(const UIRect& rect);
    virtual ~UIEncoderComponent() = default;

    // Rendu
    virtual void draw(TFT_eSPI& tft, bool force = false);
    void setDirty(bool dirty = true);
    bool isDirty() const;
    virtual void invalidate();
    virtual void update();

    // Événements encodeur
    virtual void handleEncoder(int increment);
    virtual void handleClick();
    virtual void handleLongPress();
    virtual void cancelSelection();
    virtual void handleButtonState(bool isDown);
    virtual bool wantsEncoderEvents() const;

    // Focus
    virtual void setFocus(bool focused);
    virtual bool isFocused() const;

    // Géométrie
    bool contains(int tx, int ty) const;
    bool intersects(const UIRect& other) const;
    int getWidth() const;
    int getHeight() const;
    const UIRect& getRect() const;
    virtual void setRect(const UIRect& newRect);
    virtual void setPosition(int x, int y);
    virtual UIRect getExpandedBoundingBox(TFT_eSPI& tft) const;

    // Activation
    virtual void setEnabled(bool state);
    bool isEnabled() const;
    void enable();
    void disable();
    virtual bool isInteractive() const;
    virtual bool isExpanded() const;

protected:
    // À implémenter obligatoirement dans les classes dérivées
    virtual void drawInternal(TFT_eSPI& tft, bool force) = 0;

    UIRect rect;
    bool enabled;
    bool dirty;
    bool focused;
    UIEncoderManager* _manager = nullptr;

    friend class UIEncoderManager;
};
```

---

## Référence des Méthodes Publiques

### Rendu

#### `virtual void draw(TFT_eSPI& tft, bool force = false)`
Méthode principale de dessin. Appelle `drawInternal()` uniquement si `dirty == true` ou `force == true`. C'est la méthode à appeler dans la boucle de rendu principale.

- `tft` : référence à l'objet `TFT_eSPI`
- `force` : si `true`, force le redessin même si le composant n'est pas dirty

#### `void setDirty(bool dirty = true)`
Marque le composant pour redessin. À appeler après chaque modification d'une propriété visible.

#### `bool isDirty() const`
Retourne `true` si un redessin est en attente.

#### `virtual void invalidate()`
Version "forte" de `setDirty()`. Signale qu'un redessin complet est nécessaire (par exemple après la fermeture d'une fenêtre modale qui a corrompu l'arrière-plan). Par défaut appelle `setDirty(true)`, mais peut être surchargée.

#### `virtual void update()`
Appelée périodiquement par le manager pour les animations ou défilements. Implémentation vide par défaut.

---

### Événements Encodeur

#### `virtual void handleEncoder(int increment)`
Appelée lorsque le composant a le focus et que l'encodeur est tourné.
- `increment` : `+1` pour rotation horaire, `-1` pour anti-horaire

#### `virtual void handleClick()`
Appelée lors d'un clic court sur le bouton de l'encodeur.

#### `virtual void handleLongPress()`
Appelée lors d'un appui long sur le bouton de l'encodeur.

#### `virtual void cancelSelection()`
Appelée pour annuler une sélection en cours (ex: fermer une liste déroulante). Implémentation vide par défaut.

#### `virtual void handleButtonState(bool isDown)`
Appelée à chaque changement d'état du bouton (enfoncé/relâché). Utile pour le défilement rapide maintenu. Implémentation vide par défaut.

#### `virtual bool wantsEncoderEvents() const`
Si retourne `true`, le composant reçoit les événements de rotation même sans avoir le focus principal. Utile pour un composant en "mode édition" (ex: ComboBox ouverte). Retourne `false` par défaut.

---

### Focus

#### `virtual void setFocus(bool focused)`
Donne ou retire le focus. Déclenche automatiquement `setDirty(true)` pour permettre le retour visuel.

#### `virtual bool isFocused() const`
Retourne `true` si le composant a le focus.

---

### Géométrie

#### `bool contains(int tx, int ty) const`
Retourne `true` si le point `(tx, ty)` est à l'intérieur du rectangle du composant. Utile pour les interfaces tactiles.

#### `bool intersects(const UIRect& other) const`
Retourne `true` si le rectangle du composant intersecte `other`.

#### `const UIRect& getRect() const`
Retourne le rectangle du composant (position + dimensions).

#### `int getWidth() const` / `int getHeight() const`
Retournent les dimensions du composant.

#### `virtual void setRect(const UIRect& newRect)`
Modifie la position et la taille. Appelle `setDirty(true)` automatiquement.

#### `virtual void setPosition(int x, int y)`
Modifie uniquement la position. Appelle `setDirty(true)` automatiquement.

#### `virtual UIRect getExpandedBoundingBox(TFT_eSPI& tft) const`
Retourne la zone totale occupée par le composant, y compris les parties dépliées. À surcharger pour les composants comme les ComboBox. Retourne `rect` par défaut.

---

### Activation / Désactivation

#### `virtual void setEnabled(bool state)`
Active ou désactive le composant. Un composant désactivé ne peut pas recevoir le focus et est généralement dessiné en grisé.

#### `void enable()` / `void disable()`
Raccourcis pour `setEnabled(true)` et `setEnabled(false)`.

#### `bool isEnabled() const`
Retourne l'état d'activation.

#### `virtual bool isInteractive() const`
Retourne `true` par défaut. Surchargez et retournez `false` pour les composants purement décoratifs (labels, séparateurs) — le `UIEncoderManager` les ignorera lors de la navigation.

#### `virtual bool isExpanded() const`
Retourne `false` par défaut. Surchargez et retournez `true` lorsque le composant est dans un état "déplié" (ex: liste déroulante ouverte) pour que le manager le dessine par-dessus les autres.

---

## Méthode Protégée à Implémenter

### `virtual void drawInternal(TFT_eSPI& tft, bool force) = 0`

**C'est la seule méthode obligatoire.** Toute la logique de dessin de votre composant doit se trouver ici.

- Elle est appelée par `draw()` uniquement lorsque c'est nécessaire.
- N'appelez jamais `drawInternal()` directement.
- Le paramètre `force` indique si un redessin complet est demandé — utile pour les composants qui optimisent leur rendu en ne redessinant que les parties modifiées.

---

## Exemple Complet : Créer un Bouton

```cpp
// MonBouton.h
#pragma once
#include "UIEncoderComponent.h"

class MonBouton : public UIEncoderComponent {
public:
    MonBouton(const UIRect& rect, const char* label)
        : UIEncoderComponent(rect), _label(label), _pressed(false) {}

    void handleClick() override {
        _pressed = !_pressed;
        setDirty(true);  // ← toujours marquer dirty après un changement visible
        Serial.println("Bouton cliqué !");
    }

protected:
    void drawInternal(TFT_eSPI& tft, bool force) override {
        // Couleurs selon l'état
        uint16_t bgColor    = _pressed   ? TFT_BLUE      : TFT_BLACK;
        uint16_t borderColor = isFocused() ? TFT_WHITE    : TFT_DARKGREY;
        uint16_t textColor  = TFT_WHITE;

        // Fond
        tft.fillRect(rect.x, rect.y, rect.w, rect.h, bgColor);

        // Bordure (plus épaisse si focus)
        if (isFocused()) {
            tft.drawRect(rect.x,     rect.y,     rect.w,     rect.h,     borderColor);
            tft.drawRect(rect.x + 1, rect.y + 1, rect.w - 2, rect.h - 2, borderColor);
        } else {
            tft.drawRect(rect.x, rect.y, rect.w, rect.h, borderColor);
        }

        // Texte centré
        tft.setTextColor(textColor, bgColor);
        tft.setTextDatum(MC_DATUM);
        tft.drawString(_label, rect.x + rect.w / 2, rect.y + rect.h / 2);
    }

private:
    const char* _label;
    bool _pressed;
};
```

### Utilisation dans `main.cpp`

```cpp
#include <TFT_eSPI.h>
#include "MonBouton.h"

TFT_eSPI tft;
MonBouton btnOK   ({10,  10, 100, 40}, "OK");
MonBouton btnAnnul({10,  60, 100, 40}, "Annuler");

UIEncoderComponent* composants[] = { &btnOK, &btnAnnul };
int focusIndex = 0;

void setup() {
    Serial.begin(115200);
    tft.init();
    tft.fillScreen(TFT_BLACK);

    composants[focusIndex]->setFocus(true);

    // Premier dessin forcé
    for (auto* c : composants) c->draw(tft, true);
}

void loop() {
    // --- Lire l'encodeur (exemple simplifié) ---
    int delta = lireEncodeur();   // +1 ou -1
    if (delta != 0) {
        // Déplacer le focus
        composants[focusIndex]->setFocus(false);
        focusIndex = (focusIndex + delta + 2) % 2;
        composants[focusIndex]->setFocus(true);
    }

    // Lire le clic
    if (clicDetecte()) {
        composants[focusIndex]->handleClick();
    }

    // Redessiner uniquement les composants dirty
    for (auto* c : composants) c->draw(tft);
}
```

---

## Exemple Avancé : Slider avec Valeur

```cpp
// MonSlider.h
#pragma once
#include "UIEncoderComponent.h"

class MonSlider : public UIEncoderComponent {
public:
    MonSlider(const UIRect& rect, int min, int max, int initial)
        : UIEncoderComponent(rect), _min(min), _max(max), _value(initial) {}

    void handleEncoder(int increment) override {
        int newVal = constrain(_value + increment, _min, _max);
        if (newVal != _value) {
            _value = newVal;
            setDirty(true);  // ← déclenche le redessin
        }
    }

    int getValue() const { return _value; }

protected:
    void drawInternal(TFT_eSPI& tft, bool force) override {
        // Fond
        tft.fillRect(rect.x, rect.y, rect.w, rect.h, TFT_BLACK);

        // Barre de progression
        int filled = map(_value, _min, _max, 0, rect.w - 4);
        tft.fillRect(rect.x + 2, rect.y + 2, filled, rect.h - 4, TFT_GREEN);

        // Bordure focus
        uint16_t border = isFocused() ? TFT_WHITE : TFT_DARKGREY;
        tft.drawRect(rect.x, rect.y, rect.w, rect.h, border);

        // Valeur numérique
        tft.setTextColor(TFT_WHITE, TFT_BLACK);
        tft.setTextDatum(MC_DATUM);
        tft.drawNumber(_value, rect.x + rect.w / 2, rect.y + rect.h / 2);
    }

private:
    int _min, _max, _value;
};
```

---

## Bonnes Pratiques

| Règle | Pourquoi |
|---|---|
| Toujours appeler `setDirty(true)` après un changement visible | Sans ça, le composant ne sera jamais redessiné |
| Ne jamais appeler `drawInternal()` directement | Passez par `draw()` pour respecter le dirty flag |
| Utiliser `isFocused()` dans `drawInternal()` pour le retour visuel | L'utilisateur doit savoir quel composant est actif |
| Surcharger `isInteractive()` → `false` pour les labels | Évite que le manager leur donne le focus |
| Appeler `draw(tft, true)` une fois dans `setup()` | Force le premier dessin complet de l'interface |
| Utiliser `constrain()` dans `handleEncoder()` | Empêche les valeurs hors limites |

---

## Variables Membres Protégées

| Variable | Type | Description |
|---|---|---|
| `rect` | `UIRect` | Position `(x, y)` et dimensions `(w, h)` du composant |
| `enabled` | `bool` | `false` → composant non interactif |
| `dirty` | `bool` | `true` → redessin en attente |
| `focused` | `bool` | `true` → composant actif, reçoit les événements |
| `_manager` | `UIEncoderManager*` | Pointeur vers le manager (usage avancé) |
