#pragma once
#ifndef CATA_SRC_MOBILE_TOUCH_H
#define CATA_SRC_MOBILE_TOUCH_H

#if defined(__ANDROID__)

#include <optional>
#include <string>
#include <vector>

#include "action.h"
#include "coordinates.h"
#include "point.h"

// Mobile : toucher une case de la carte montre ce qu'on peut y faire.
namespace mobile_touch
{

enum class result : int {
    // rien de spécial ici : laisser le comportement d'origine (trajet)
    fallthrough,
    // menu fermé ou information affichée : aucune action
    cancelled,
    // `act` contient l'action choisie
    chosen
};

/**
 * Choisit l'action pour une case touchée, en ouvrant un menu si la case contient quelque chose.
 * @param always_menu vrai pour un appui long : le menu s'ouvre toujours
 */
result choose_tile_action( action_id &act, const tripoint &p, bool always_menu );

/** Case imposée au prochain « où ? » (ouvrir, défoncer, saisir), pour ne pas la redemander. */
void set_forced_tile( const std::optional<tripoint> &p );
std::optional<tripoint> take_forced_tile();

/** Texte français ou anglais selon la langue du jeu. */
std::string tr( const char *fr, const char *en );

} // namespace mobile_touch

#endif // __ANDROID__
#endif // CATA_SRC_MOBILE_TOUCH_H
