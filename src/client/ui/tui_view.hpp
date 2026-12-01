#pragma once

#include "app/client_controller.hpp"

#include <ftxui/component/screen_interactive.hpp>
#include <memory>

namespace client {

class TuiView {
public:
    explicit TuiView(std::shared_ptr<ClientController> controller);

    // Запуск цикла отображения терминала (блокирующий вызов для главного потока)
    void run();

private:
    std::shared_ptr<ClientController> controller_;
    ftxui::ScreenInteractive screen_;
};

}