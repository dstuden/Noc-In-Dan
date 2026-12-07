#pragma once

#include "Tomos/core/layers/TSceneLayer.hh"

namespace NocInDan
{

    class GameLayer : public Tomos::TSceneLayer
    {
    public:
        explicit GameLayer( float p_quitAfter = 0.0f );

        void onAttach() override;
        void onUpdate( float p_dt ) override;

    private:
        float m_quitAfter = 0.0f;
    };

}  // namespace NocInDan
