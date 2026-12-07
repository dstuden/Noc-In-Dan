#pragma once

#include <type_traits>
#include <vector>

#include "../scenes/InGameScene.hh"
#include "Tomos/systems/script/TScript.hh"

namespace NocInDan
{
    template<typename T, auto t_slot>
    class TrackedScript : public Tomos::TScript
    {
    public:
        void onAttach() override
        {
            m_scene = dynamic_cast<InGameScene*>( &scene() );
            if ( m_scene == nullptr ) return;
            if constexpr ( g_kSingle )
                m_scene->*t_slot = self();
            else
                ( m_scene->*t_slot ).push_back( self() );
        }

        void onDetach() override
        {
            if ( m_scene == nullptr ) return;
            if constexpr ( g_kSingle )
            {
                if ( m_scene->*t_slot == self() ) m_scene->*t_slot = nullptr;
            }
            else
                std::erase( m_scene->*t_slot, self() );
        }

    protected:
        InGameScene* m_scene = nullptr;

    private:
        static constexpr bool g_kSingle = std::is_same_v<decltype( t_slot ), T * InGameScene::*>;

        T* self() { return static_cast<T*>( this ); }
    };
}  // namespace NocInDan
