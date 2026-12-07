#include <charconv>
#include <cstdint>
#include <iostream>
#include <string>
#include <string_view>

#include "App.hh"
#include "Tomos/util/cli/TCliArgs.hh"
#include "Tomos/util/path/TPath.hh"
#include "scenes/InGameScene.hh"

namespace
{
    template<typename T>
    bool parseOption( std::string_view p_name, std::string_view p_text, T& p_out )
    {
        if ( p_text.empty() || std::from_chars( p_text.data(), p_text.data() + p_text.size(), p_out ).ec == std::errc{} ) return true;
        std::cerr << p_name << " expects a number, got '" << p_text << "'\n";
        return false;
    }
}  // namespace

int main( int argc, char** argv )
{
    std::string configPath;
    std::string seedText;
    std::string quitText;

    Tomos::TCliArgs args;
    args.addOption( "--config", &configPath, "Path to tomos.json" );
    args.addOption( "--seed", &seedText, "World seed (random when omitted)" );
    args.addOption( "--quit-after", &quitText, "Exit cleanly after this many seconds (for profiling and sanitizer runs)" );

    if ( !args.parse( argc, argv ) || args.helpRequested() )
    {
        std::cout << args.helpText( argv[ 0 ] != nullptr ? argv[ 0 ] : "NocInDan" );
        return args.helpRequested() ? 0 : 1;
    }

    uint64_t seed      = 0;
    float    quitAfter = 0.0f;
    if ( !parseOption( "--seed", seedText, seed ) || !parseOption( "--quit-after", quitText, quitAfter ) ) return 1;
    if ( !seedText.empty() ) NocInDan::setWorldSeed( seed );

    if ( !configPath.empty() ) Tomos::TPath::setConfigPath( configPath );

    NocInDan::App app( quitAfter );
    app.run();
    return 0;
}
