#pragma once

#include "Tomos/core/app/TApplication.hh"

namespace NocInDan
{

    class App : public Tomos::TApplication
    {
    public:
        explicit App( float p_quitAfter = 0.0f );
    };

}  // namespace NocInDan
