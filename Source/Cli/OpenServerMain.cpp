#include "Server/RestServer.hpp"

#include <CLI/CLI.hpp>
#include <cstdint>

int main(int argc, char** argv)
{
    auto app = CLI::App{"CodeBrowser REST server"};
    auto host = std::string{"127.0.0.1"};
    auto port = std::uint16_t{7788};
    auto dev = false;

    app.add_option("--host", host, "Bind host");
    app.add_option("--port", port, "Bind port");
    app.add_flag("--dev", dev, "Enable development mode");

    CLI11_PARSE(app, argc, argv);

    return CodeBrowser::Server::RestServer{host, port, dev}.Run();
}
