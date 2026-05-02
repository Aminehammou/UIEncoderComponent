# UIEncoderComponent

**Classe de base abstraite pour les interfaces utilisateur contrôlées par encodeur rotatif sur microcontrôleurs.**

Conçue pour les projets embarqués (ESP32, STM32, Arduino…) où l'interaction se fait via un encodeur rotatif (tourner + cliquer) plutôt qu'un écran tactile. Elle s'appuie sur la bibliothèque [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) pour le rendu graphique.

---

## Fonctionnalités

- **Modèle de focus** : un seul composant actif à la fois, recevant les événements encodeur
- **Dirty flag** : redessin conditionnel — seuls les composants modifiés sont redessinés
- **Événements encodeur** : rotation (`handleEncoder`), clic court (`handleClick`), appui long (`handleLongPress`)
- **Activation/désactivation** : `enable()` / `disable()`
- **Géométrie** : `contains()`, `intersects()`, `setRect()`, `setPosition()`
- **Extensible** : une seule méthode obligatoire à implémenter — `drawInternal()`

---

## Dépendances

| Bibliothèque | Version minimale |
|---|---|
| [TFT_eSPI](https://github.com/Bodmer/TFT_eSPI) | 2.5.0 |

---

## Installation

### PlatformIO

Ajoutez dans votre `platformio.ini` :

```ini
lib_deps =
    Bodmer/TFT_eSPI @ ^2.5.0
    ; Copiez UIEncoderComponent dans lib/ ou ajoutez le chemin local
```

Copiez les fichiers `UIEncoderComponent.h` et `UIEncoderComponent.cpp` dans votre dossier `lib/UIComponent/`.

### Arduino IDE

1. Téléchargez le dépôt en ZIP
2. **Croquis → Inclure une bibliothèque → Ajouter la bibliothèque .ZIP...**
3. Installez également **TFT_eSPI** via le gestionnaire de bibliothèques

---

## Démarrage rapide

### 1. Créer un composant personnalisé

Héritez de `UIEncoderComponent` et implémentez `drawInternal()` :

```cpp
// MonBouton.h
#pragma once
#include "UIEncoderComponent.h"

class MonBouton : public UIEncoderComponent {
public:
    MonBouton(const UIRect& rect, const char* label)
        : UIEncoderComponent(rect), _label(label) {}

    void handleClick() override {
        Serial.println("Bouton cliqué !");
        // Déclencher votre action ici
    }

protected:
    void drawInternal(TFT_eSPI& tft, bool force) override {
        uint16_t bgColor = isFocused() ? TFT_DARKGREY : TFT_BLACK;
        uint16_t borderColor = isFocused() ? TFT_WHITE : TFT_DARKGREY;

        tft.fillRect(rect.x, rect.y, rect.w, rect.h, bgColor);
        tft.drawRect(rect.x, rect.y, rect.w, rect.h, borderColor);

        tft.setTextColor(TFT_WHITE, bgColor);
        tft.setTextDatum(MC_DATUM);
        tft.drawString(_label, rect.x + rect.w / 2, rect.y + rect.h / 2);
    }

private:
    const char* _label;
};
```

### 2. Utiliser le composant dans la boucle principale

```cpp
#include <TFT_eSPI.h>
#include "MonBouton.h"

TFT_eSPI tft;
MonBouton bouton({10, 10, 100, 40}, "OK");

void setup() {
    tft.init();
    tft.fillScreen(TFT_BLACK);

    bouton.setFocus(true);   // Donne le focus au bouton
    bouton.draw(tft, true);  // Premier dessin forcé
}

void loop() {
    // Simuler un événement encodeur (à remplacer par votre lecture d'encodeur)
    // bouton.handleEncoder(+1);
    // bouton.handleClick();

    bouton.draw(tft);  // Ne redessine que si dirty == true
}
```

---

## Référence de l'API

### Constructeur

```cpp
UIEncoderComponent(const UIRect& rect);
```
`rect` — position `(x, y)` et dimensions `(w, h)` du composant sur l'écran.

---

### Rendu

| Méthode | Description |
|---|---|
| `draw(tft, force=false)` | Dessine le composant si `dirty` ou si `force=true`. À appeler dans la boucle principale. |
| `setDirty(bool)` | Marque le composant pour redessin. Appelez-le après chaque changement d'état. |
| `isDirty()` | Retourne `true` si un redessin est en attente. |
| `invalidate()` | Force un redessin complet (utile après fermeture d'une fenêtre modale). |
| `update()` | Appelée périodiquement pour les animations. Surchargeable. |

---

### Événements encodeur

| Méthode | Déclencheur | Usage typique |
|---|---|---|
| `handleEncoder(int increment)` | Rotation de l'encodeur | Changer une valeur, défiler une liste |
| `handleClick()` | Clic court | Valider, cocher, entrer dans un sous-menu |
| `handleLongPress()` | Appui long | Menu contextuel, retour arrière |
| `handleButtonState(bool isDown)` | État brut du bouton | Défilement rapide maintenu |
| `cancelSelection()` | Annulation | Fermer une liste déroulante |
| `wantsEncoderEvents()` | — | Retourner `true` pour capturer l'encodeur même sans focus principal |

---

### Focus

| Méthode | Description |
|---|---|
| `setFocus(bool)` | Donne ou retire le focus. Déclenche automatiquement un redessin. |
| `isFocused()` | Retourne `true` si le composant a le focus. |

---

### Géométrie

| Méthode | Description |
|---|---|
| `getRect()` | Retourne le `UIRect` du composant. |
| `getWidth()` / `getHeight()` | Dimensions du composant. |
| `setRect(UIRect)` | Modifie position et taille. |
| `setPosition(x, y)` | Modifie uniquement la position. |
| `contains(tx, ty)` | Teste si un point est dans le composant (utile pour le tactile). |
| `intersects(UIRect)` | Teste l'intersection avec un autre rectangle. |
| `getExpandedBoundingBox(tft)` | Zone totale occupée (à surcharger pour les composants dépliables). |

---

### Activation

| Méthode | Description |
|---|---|
| `setEnabled(bool)` | Active ou désactive le composant. |
| `enable()` / `disable()` | Raccourcis. |
| `isEnabled()` | Retourne l'état d'activation. |
| `isInteractive()` | Retourner `false` pour les composants décoratifs (labels, séparateurs). |
| `isExpanded()` | Retourner `true` si le composant est déplié (ex: ComboBox ouverte). |

---

### Méthode à implémenter (obligatoire)

```cpp
protected:
    virtual void drawInternal(TFT_eSPI& tft, bool force) = 0;
```

C'est la seule méthode **obligatoire**. Toute la logique de dessin de votre composant va ici.
Le paramètre `force` indique si un redessin complet est demandé — utile pour les composants
qui optimisent leur rendu en ne redessinant que les parties modifiées.

---

## Cycle de vie d'un composant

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

## Bonnes pratiques

**Toujours appeler `setDirty(true)` après un changement d'état visible :**
```cpp
void MonSlider::setValue(int val) {
    _value = val;
    setDirty(true);  // ← indispensable pour déclencher le redessin
}
```

**Utiliser `isFocused()` dans `drawInternal()` pour le retour visuel :**
```cpp
void drawInternal(TFT_eSPI& tft, bool force) override {
    uint16_t border = isFocused() ? TFT_YELLOW : TFT_DARKGREY;
    tft.drawRect(rect.x, rect.y, rect.w, rect.h, border);
}
```

**Ne jamais appeler `drawInternal()` directement** — passez toujours par `draw()`.

**Pour les composants décoratifs** (labels, lignes de séparation), surchargez `isInteractive()` :
```cpp
bool isInteractive() const override { return false; }
```
Le `UIEncoderManager` ignorera ce composant lors de la navigation au focus.

---

## Licence

MIT — voir [LICENSE](LICENSE)

## Auteur

**HAMMOU Mohammed el Amine** — mohammed.el.amine.hammou@gmail.com
