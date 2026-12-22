#if defined(__ANDROID__)

#include "mobile_touch.h"

#include <functional>
#include <utility>

#include "avatar.h"
#include "color.h"
#include "creature.h"
#include "creature_tracker.h"
#include "game.h"
#include "item.h"
#include "item_location.h"
#include "line.h"
#include "map.h"
#include "mapdata.h"
#include "messages.h"
#include "monster.h"
#include "npc.h"
#include "output.h"
#include "string_formatter.h"
#include "ui.h"
#include "vehicle.h"
#include "vpart_position.h"

bool android_ui_french();

namespace mobile_touch
{

static std::optional<tripoint> forced_tile;

void set_forced_tile( const std::optional<tripoint> &p )
{
    forced_tile = p;
}

std::optional<tripoint> take_forced_tile()
{
    const std::optional<tripoint> ret = forced_tile;
    forced_tile = std::nullopt;
    return ret;
}

std::string tr( const char *fr, const char *en )
{
    return android_ui_french() ? fr : en;
}

// Se mettre en route vers une case (threshold = 1 : s'arrêter juste à côté)
static result walk_to( action_id &act, const tripoint &p, const int threshold )
{
    avatar &you = get_avatar();
    const std::optional<std::vector<tripoint_bub_ms>> route = g->safe_route_to( you,
            tripoint_bub_ms( p ), threshold, []( const std::string & msg ) {
        add_msg( msg );
    } );
    if( !route || route->empty() ) {
        return result::cancelled;
    }
    you.set_destination( *route );
    act = you.get_next_auto_move_direction();
    if( act == ACTION_NULL ) {
        you.clear_destination();
        return result::cancelled;
    }
    return result::chosen;
}

static std::string tile_title( const tripoint &p, const Creature *c, const bool self )
{
    map &here = get_map();
    std::string title;
    if( self ) {
        title = tr( "Vous", "You" );
    } else if( c ) {
        title = c->disp_name( false, true );
    }
    std::string ground;
    if( const optional_vpart_position vp = here.veh_at( p ) ) {
        ground = vp->vehicle().name;
    } else {
        ground = here.name( p );
    }
    return title.empty() ? uppercase_first_letter( ground ) : title + " - " + ground;
}

result choose_tile_action( action_id &act, const tripoint &p, const bool always_menu )
{
    avatar &you = get_avatar();
    map &here = get_map();
    const int dist = square_dist( p, you.pos() );
    if( p.z != you.posz() ) {
        return result::fallthrough;
    }
    const bool self = dist == 0;
    const bool near = dist == 1;

    Creature *c = self ? nullptr : get_creature_tracker().creature_at( p, true );
    if( c && !you.sees( *c ) ) {
        c = nullptr;
    }
    const bool hostile = c && c->attitude_to( you ) == Creature::Attitude::HOSTILE;
    const action_id step = near ? get_movement_action_from_delta( p - you.pos(),
                           iso_rotate::yes ) : ACTION_NULL;

    // En combat, une tape sur l'ennemi au contact frappe tout de suite
    if( near && hostile && !always_menu ) {
        act = step;
        return result::chosen;
    }

    const bool can_open = near && can_interact_at( ACTION_OPEN, p );
    const bool can_pickup = can_interact_at( ACTION_PICKUP, p );
    const bool can_examine = !self && can_interact_at( ACTION_EXAMINE, p );
    const bool passable = here.passable( p );

    // Porte fermée sans rien d'autre : une tape l'ouvre
    if( can_open && !can_pickup && !c && !always_menu && !here.veh_at( p ) ) {
        set_forced_tile( p );
        act = ACTION_OPEN;
        return result::chosen;
    }

    if( !always_menu ) {
        const bool can_vertical = self && ( can_interact_at( ACTION_MOVE_UP, p ) ||
                                            can_interact_at( ACTION_MOVE_DOWN, p ) );
        const bool something = c || can_pickup || can_examine || can_vertical ||
                               ( near && !passable );
        if( !something ) {
            if( self ) {
                act = ACTION_PAUSE;
                return result::chosen;
            }
            if( near ) {
                act = step;
                return result::chosen;
            }
            return result::fallthrough;
        }
    }

    std::vector<std::pair<std::string, std::function<result()>>> choices;
    const auto add = [&]( const std::string & label, const action_id a, const bool forced = false ) {
        choices.emplace_back( label, [&act, a, forced, p]() {
            if( forced ) {
                set_forced_tile( p );
            }
            act = a;
            return result::chosen;
        } );
    };

    if( self ) {
        add( tr( "Attendre un tour", "Wait one turn" ), ACTION_PAUSE );
    }
    if( c ) {
        if( !hostile && near ) {
            add( c->is_npc() ? tr( "Parler / interagir", "Talk / interact" ) :
                 tr( "Interagir", "Interact" ), ACTION_EXAMINE );
        }
        const item_location weapon = you.get_wielded_item();
        if( weapon && ( weapon->is_gun() ||
                        ( !near && weapon->current_reach_range( you ) >= dist ) ) ) {
            choices.emplace_back( weapon->is_gun() ? tr( "Tirer", "Fire" ) :
            tr( "Frapper à distance", "Reach attack" ), [&act, &you, c]() {
                // La visée s'ouvre directement sur la cible touchée
                you.last_target = g->shared_from( *c );
                act = ACTION_FIRE;
                return result::chosen;
            } );
        }
        if( near ) {
            add( hostile ? tr( "Attaquer", "Attack" ) : tr( "Avancer / attaquer", "Move into / attack" ), step );
        }
    }
    if( can_pickup && dist <= 1 ) {
        std::string first;
        int count = 0;
        for( const item &it : here.i_at( p ) ) {
            if( count++ == 0 ) {
                first = it.tname();
            }
        }
        std::string label = tr( "Ramasser", "Pick up" );
        if( count == 1 ) {
            label += string_format( " : %s", first );
        } else if( count > 1 ) {
            label += string_format( tr( " (%d objets)", " (%d items)" ), count );
        }
        add( label, ACTION_PICKUP );
    }
    if( can_open ) {
        add( tr( "Ouvrir", "Open" ), ACTION_OPEN, true );
    }
    if( near && !c && can_interact_at( ACTION_CLOSE, p ) ) {
        add( tr( "Fermer", "Close" ), ACTION_CLOSE );
    }
    if( near && !c && can_examine ) {
        add( here.veh_at( p ) ? tr( "Véhicule : options", "Vehicle options" ) :
             tr( "Utiliser / examiner", "Use / examine" ), ACTION_EXAMINE );
    }
    if( self ) {
        if( can_interact_at( ACTION_MOVE_UP, p ) ) {
            add( tr( "Monter", "Go up" ), ACTION_MOVE_UP );
        }
        if( can_interact_at( ACTION_MOVE_DOWN, p ) ) {
            add( tr( "Descendre", "Go down" ), ACTION_MOVE_DOWN );
        }
        if( can_interact_at( ACTION_BUTCHER, p ) ) {
            add( tr( "Dépecer / démonter", "Butcher / disassemble" ), ACTION_BUTCHER );
        }
    }
    if( passable && !c && !self ) {
        if( near ) {
            add( tr( "Aller ici", "Walk here" ), step );
        } else {
            choices.emplace_back( tr( "Aller ici", "Walk here" ), [&act, p]() {
                return walk_to( act, p, 0 );
            } );
        }
    }
    if( dist > 1 && ( c || !passable || can_examine ) ) {
        choices.emplace_back( tr( "Aller juste à côté", "Walk next to it" ), [&act, p]() {
            return walk_to( act, p, 1 );
        } );
    }
    if( near && !c ) {
        if( here.veh_at( p ) || ( here.has_furn( p ) && here.furn( p )->move_str_req >= 0 ) ) {
            add( tr( "Saisir pour déplacer", "Grab to move" ), ACTION_GRAB, true );
        }
        if( here.is_bashable( p ) || here.veh_at( p ) ) {
            add( tr( "Défoncer", "Smash" ), ACTION_SMASH, true );
        }
    }
    if( !self ) {
        choices.emplace_back( tr( "Regarder en détail", "Look closely" ), [p]() {
            g->extended_description( p );
            return result::cancelled;
        } );
    }

    uilist menu;
    menu.text = tile_title( p, c, self );
    int i = 0;
    for( const auto &choice : choices ) {
        menu.entries.emplace_back( i++, true, std::nullopt, choice.first );
    }
    menu.query();
    if( menu.ret < 0 || menu.ret >= static_cast<int>( choices.size() ) ) {
        return result::cancelled;
    }
    return choices[menu.ret].second();
}

} // namespace mobile_touch

#endif // __ANDROID__
