#include "src/WordPlayApp/WordPlayLayer.hpp"

#include <VelyraAppFramework/Application.hpp>

#include <iostream>

int main(const int argc, const char* argv[]) {
    using namespace WordPlay;

    const App::ProgramArgs args(argv, argv + argc);
    try {
        App::ApplicationDesc desc;
        desc.applicationName = "WordPlay";
        desc.settings.enableSave = true;
        App::Application app(desc, args);
        app.createAppLayer<WordPlayLayer>();
        app.run();
    }
    catch (const std::exception& e) {
        std::cerr << "Application failed to start: " << e.what() << std::endl;
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
