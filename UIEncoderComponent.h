// lib/UIComponent/UIEncoderComponent.h

#ifndef UIENCODERCOMPONENT_H
#define UIENCODERCOMPONENT_H

#include <TFT_eSPI.h>
#include "../UITypes/UIRect.h"

class UIEncoderManager; // Déclaration anticipée pour éviter les dépendances circulaires

/**
 * @class UIEncoderComponent
 * @brief Classe de base pour tous les éléments graphiques (widgets) de l'interface utilisateur.
 * @version 2.0
 * @date 2024-07-15
 *
 * @details
 * ### Rôle et Philosophie
 * `UIEncoderComponent` est le "parent" de tous les autres composants comme les boutons, les sliders, les listes, etc.
 * Elle a été conçue pour des interfaces contrôlées par un **encodeur rotatif** (tourner + cliquer),
 * ce qui est courant dans les projets embarqués où un écran tactile n'est pas disponible ou souhaitable.
 *
 * L'idée principale est de créer une interface réactive et efficace en ne redessinant que ce qui a changé.
 *
 * ### Concepts Clés pour les Débutants
 *
 * 1.  **Héritage :** Pour créer votre propre composant (par exemple, un VU-mètre), vous devez créer une nouvelle classe
 *     qui "hérite" de `UIEncoderComponent`. En C++, on écrit : `class MonVumetre : public UIEncoderComponent { ... };`
 *     Votre classe devra alors obligatoirement implémenter la méthode `drawInternal()`.
 *
 * 2.  **Le "Dirty Flag" (Indicateur de "Salissure") :** Pour économiser les ressources, on ne redessine pas tout l'écran
 *     à chaque boucle. Chaque composant possède un indicateur (un `bool dirty`). S'il est `true`, cela signifie
 *     "mon apparence a changé, je dois être redessiné". Une fois le dessin effectué, l'indicateur est remis à `false`.
 *     Pour marquer un composant comme nécessitant un redessin, on appelle sa méthode `setDirty(true)`.
 *
 * 3.  **Le Focus :** Dans une interface sans souris, un seul composant peut être "actif" à la fois. C'est celui
 *     qui a le "focus". Le composant qui a le focus reçoit les événements de l'encodeur (rotation, clic).
 *     Le `UIEncoderManager` est responsable de donner et de retirer le focus aux composants.
 *
 * 4.  **Le Cycle de Vie d'un Composant :**
 *     - **Création :** Un composant est créé avec une position et une taille (`UIRect`).
 *     - **Ajout au Manager :** Il est ajouté au `UIEncoderManager` qui va le gérer.
 *     - **Événements :** Le manager lui envoie des événements (`handleEncoder`, `handleClick`, `setFocus`).
 *     - **Mise à jour de l'état :** En réponse à un événement, le composant change son état interne (ex: un slider change sa valeur).
 *       Il appelle alors `setDirty(true)` pour signaler qu'il doit être redessiné.
 *     - **Dessin :** Le manager appelle la méthode `draw()` du composant. Si l'indicateur `dirty` est `true`,
 *       `draw()` appelle à son tour `drawInternal()`, où le code de dessin spécifique au composant est exécuté.
 */
class UIEncoderComponent {
public:
    /**
     * @brief Constructeur de UIEncoderComponent.
     * @param rect Un objet `UIRect` qui définit la zone rectangulaire (position x, y et dimensions w, h)
     *             où le composant sera dessiné sur l'écran.
     */
    UIEncoderComponent(const UIRect& rect);

    /**
     * @brief Destructeur virtuel.
     * @details Essentiel dans une classe de base avec des fonctions virtuelles pour garantir que les
     *          destructeurs des classes dérivées sont appelés correctement.
     */
    virtual ~UIEncoderComponent() = default;

    // --- Méthodes de Rendu ---

    /**
     * @brief Méthode publique pour dessiner le composant. C'est celle que le système appelle.
     * @details Cette méthode contient la logique du "dirty flag". Elle ne fait rien si le composant
     *          n'a pas besoin d'être redessiné. Si un redessin est nécessaire (`isDirty()` est `true`
     *          ou `force` est `true`), elle appelle `drawInternal()` puis réinitialise l'indicateur `dirty`.
     *          Vous ne devriez normalement pas avoir à la surcharger.
     * @param tft Référence à l'objet `TFT_eSPI` pour dessiner sur l'écran.
     * @param force Si `true`, force le redessin même si le composant n'est pas marqué comme "dirty".
     *              Utile pour un rafraîchissement complet de l'écran.
     */
    virtual void draw(TFT_eSPI& tft, bool force = false);

    // --- Méthodes de Gestion d'Événements (Encodeur) ---

    /**
     * @brief Gère les rotations de l'encodeur.
     * @details Cette méthode est appelée par le `UIEncoderManager` lorsque le composant a le focus
     *          et que l'utilisateur tourne l'encodeur.
     * @param increment La valeur du changement. Typiquement +1 ou -1.
     */
    virtual void handleEncoder(int increment);

    /**
     * @brief Gère un clic court sur le bouton de l'encodeur.
     * @details Appelée par le `UIEncoderManager` lorsque le composant a le focus.
     */
    virtual void handleClick();
    
    /**
     * @brief Gère un appui long sur le bouton de l'encodeur.
     * @details Appelée par le `UIEncoderManager` lorsque le composant a le focus.
     */
    virtual void handleLongPress();

    /**
     * @brief Gère une demande d'annulation (par exemple, via un bouton "Retour" ou "Échap").
     * @details Utile pour les composants qui ont un état interne complexe (comme une liste déroulante
     *          ouverte qui doit se fermer). Par défaut, ne fait rien.
     */
    virtual void cancelSelection() {}

    /**
     * @brief Permet de réagir à l'état brut du bouton (enfoncé ou relâché).
     * @details Peut être utile pour des interactions spécifiques comme le défilement rapide
     *          tant que le bouton est maintenu enfoncé.
     * @param isDown `true` si le bouton est actuellement enfoncé, `false` sinon.
     */
    virtual void handleButtonState(bool isDown) { /* Implémentation par défaut vide */ };

    /**
     * @brief Déclare si le composant veut "capturer" les événements de l'encodeur.
     * @details Si cette méthode retourne `true`, le `UIEncoderManager` enverra les événements
     *          de rotation à ce composant même s'il n'a pas le focus principal. C'est utile
     *          pour un composant en "mode édition" (ex: une ComboBox ouverte) qui doit réagir
     *          à l'encodeur pendant que le focus de la page reste sur la ComboBox.
     * @return `true` si le composant veut intercepter les événements, `false` sinon.
     */
    virtual bool wantsEncoderEvents() const { return false; }


    // --- Gestion du Focus ---

    /**
     * @brief Donne ou retire le focus au composant.
     * @details Un composant qui a le focus est visuellement différent (ex: une bordure de couleur)
     *          et est le seul à recevoir les événements de l'encodeur (sauf si `wantsEncoderEvents` est utilisé).
     *          Cette méthode met automatiquement le composant à "dirty" pour qu'il se redessine.
     * @param focused `true` pour donner le focus, `false` pour le retirer.
     */
    virtual void setFocus(bool focused);

    /**
     * @brief Vérifie si le composant a actuellement le focus.
     * @return `true` si le composant a le focus.
     */
    virtual bool isFocused() const;

    // --- État et Géométrie ---
    /**
     * @brief Vérifie si un point (coordonnées x, y) se trouve à l'intérieur du rectangle du composant.
     * @details Principalement utile pour les interfaces tactiles pour détecter un clic, mais peut aussi
     *          servir pour d'autres logiques de positionnement.
     * @param tx Coordonnée X du point.
     * @param ty Coordonnée Y du point.
     * @return `true` si le point est à l'intérieur, `false` sinon.
     */
    bool contains(int tx, int ty) const;
    /**
     * @brief Vérifie si le rectangle de ce composant est en intersection avec un autre rectangle.
     * @details Utile pour détecter les superpositions entre composants.
     * @param other L'autre rectangle à vérifier.
     * @return `true` s'il y a une intersection, `false` sinon.
     */
    bool intersects(const UIRect& other) const;

    /**
     * @brief Marque le composant comme "dirty", indiquant qu'il doit être redessiné.
     * @details Appelez cette méthode depuis votre classe dérivée chaque fois qu'une propriété
     *          qui affecte l'apparence du composant est modifiée.
     *          Exemple: `_valeur = nouvelleValeur; setDirty(true);`
     * @param dirty L'état de l'indicateur. `true` par défaut.
     */
    void setDirty(bool dirty = true);

    /**
     * @brief Vérifie si le composant est marqué comme "dirty".
     * @return `true` si le composant doit être redessiné.
     */
    bool isDirty() const;

    /**
     * @brief Invalide le composant, signalant qu'il a besoin d'un redessin complet.
     * @details C'est une version "forte" de `setDirty()`. Quand on ferme une fenêtre modale,
     *          l'arrière-plan est corrompu. Un simple `setDirty()` pourrait ne déclencher qu'un
     *          redessin partiel. `invalidate()` est un signal pour dire "redessine-toi entièrement".
     *          Par défaut, elle appelle `setDirty()`, mais les composants complexes la surchargent.
     */
    virtual void invalidate() { setDirty(true); }

    /** @brief Obtient la largeur du composant. */
    virtual int getWidth() const;
    /** @brief Obtient la hauteur du composant. */
    virtual int getHeight() const;
    /** @brief Obtient le rectangle (position et dimensions) du composant. */
    const UIRect& getRect() const;

    /**
     * @brief Modifie la position et la taille du composant.
     * @details Marque automatiquement le composant comme "dirty".
     */
    virtual void setRect(const UIRect& newRect);

    /**
     * @brief Modifie la position (x, y) du composant.
     * @details Marque automatiquement le composant comme "dirty".
     */
    virtual void setPosition(int x, int y);

    // --- Activation/Désactivation ---

    /**
     * @brief Active ou désactive le composant.
     * @details Un composant désactivé ne peut pas recevoir le focus et est généralement
     *          dessiné différemment (ex: grisé) pour indiquer qu'il n'est pas interactif.
     * @param state `true` pour activer, `false` pour désactiver.
     */
    virtual void setEnabled(bool state);

    /** @brief Vérifie si le composant est activé. */
    bool isEnabled() const;
    /** @brief Raccourci pour `setEnabled(true)`. */
    void enable();
    /** @brief Raccourci pour `setEnabled(false)`. */
    void disable();

    /**
     * @brief Indique si le composant est interactif (peut recevoir le focus).
     * @details Par défaut, les composants sont interactifs. Vous pouvez surcharger cette méthode
     *          pour créer des composants purement décoratifs (comme un `UILabel`) qui ne
     *          seront jamais sélectionnés par le `UIEncoderManager`.
     * @return `true` si le composant est interactif.
     */
    virtual bool isInteractive() const { return true; }

    /**
     * @brief Indique si le composant est dans un état 'développé' (par exemple une liste déroulante ouverte).
     * @details Par défaut, les composants ne sont pas 'développables'. Cette méthode est surchargée
     *          par des composants comme UIEncoderComboBox pour signaler qu'ils doivent être dessinés
     *          par-dessus les autres.
     * @return 'true' si le composant est développé, 'false' sinon.
     */
    virtual bool isExpanded() const { return false; }

    /**
     * @brief Met à jour le composant (pour les animations, défilements, etc.).
     * @details Méthode virtuelle que les composants peuvent surcharger pour implémenter
     *          des mises à jour périodiques comme les animations de défilement.
     */
    virtual void update() {}

    /**
     * @brief Obtient la boîte englobante complète du composant, y compris les parties dépliées.
     * @details Par défaut, retourne le rectangle de base du composant. Doit être surchargée par
     *          les composants qui peuvent se déplier (ex: ComboBox) pour retourner la zone
     *          totale qu'ils occupent à l'écran.
     * @return Un UIRect représentant la zone totale occupée.
     */
    virtual UIRect getExpandedBoundingBox(TFT_eSPI& tft) const;

protected:
    /**
     * @brief Méthode de dessin interne (virtuelle pure).
     * @details **C'est la méthode la plus importante à implémenter pour un débutant.**
     *          Toute la logique de dessin de votre composant doit se trouver ici.
     *          Elle est appelée par la méthode `draw()` publique uniquement lorsque c'est nécessaire.
     *          N'appelez jamais `drawInternal()` directement.
     * @param tft Référence à l'objet `TFT_eSPI` pour dessiner.
     * @param force Indique si un redessin complet est forcé. Utile pour les composants
     *              qui ont des optimisations de dessin partiel.
     */
    virtual void drawInternal(TFT_eSPI& tft, bool force) = 0;

    // --- Variables Membres Protégées ---

    /// @brief Le rectangle définissant la zone du composant sur l'écran.
    UIRect rect;
    /// @brief État d'activation du composant. Si `false`, il n'est pas interactif.
    bool enabled;
    /// @brief L'indicateur "dirty". Si `true`, le composant sera redessiné au prochain cycle.
    bool dirty;
    /// @brief Si `true`, le composant a le focus et reçoit les événements de l'encodeur.
    bool focused;
    
    /// @brief Pointeur vers le manager global pour permettre au composant de communiquer avec lui (rarement utilisé).
    UIEncoderManager* _manager = nullptr;

    /// @brief Le UIEncoderManager est déclaré "ami" pour qu'il puisse accéder aux membres privés/protégés si nécessaire.
    friend class UIEncoderManager;
};

#endif // UIENCODERCOMPONENT_H