#include "GameLayer.hh"

#include "../intro/Intro.hh"
#include "../scenes/InGameScene.hh"
#include "Tomos/core/app/TApplication.hh"
#include "Tomos/util/logger/TLogger.hh"

namespace NocInDan
{
    GameLayer::GameLayer( float p_quitAfter ) : TSceneLayer( "Game" ), m_quitAfter( p_quitAfter ) {}

    void GameLayer::onAttach()
    {
        TSceneLayer::onAttach();

        auto* gpu = Tomos::TApplication::get().gpu();
        if ( gpu == nullptr )
        {
            TLOG_ERROR() << "[GameLayer] no GPU";
            return;
        }
        spawnIntro( scene(), *gpu );
    }

    void GameLayer::onUpdate( float p_dt )
    {
        TSceneLayer::onUpdate( p_dt );
        if ( auto* game = dynamic_cast<InGameScene*>( &scene() ) ) game->flushDespawns();
        if ( m_quitAfter > 0.0f && ( m_quitAfter -= p_dt ) <= 0.0f ) Tomos::TApplication::get().close();
    }
}  // namespace NocInDan
