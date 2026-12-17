#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>
#include <utility>

#include <client/app/client_controller.hpp>
#include <ftxui/component/component.hpp>
#include <ftxui/component/screen_interactive.hpp>
#include <ftxui/dom/elements.hpp>

namespace client {

  class TuiView {
  public:
    explicit TuiView(std::shared_ptr<ClientController> controller);

    void run();

  private:
    ftxui::Component create_header_component();
    ftxui::Component create_schedule_tab();
    ftxui::Component create_catalog_tab();

    ftxui::Element render_lesson(const common::LessonItem& lesson, bool is_important);
    ftxui::Element render_day(const common::DaySchedule& day);

    void sync_menus(); 

    std::shared_ptr<ClientController> controller_;
    ftxui::ScreenInteractive screen_;

    int active_tab_ = 0;
    int catalog_type_ = 0; // 0 = Группы, 1 = Преподаватели

    int selected_fav_ = 0;
    std::vector<std::string> fav_labels_;
    std::vector<common::FavoriteItem> fav_items_;

    int selected_group_ = 0;
    std::vector<std::string> group_labels_;
    std::vector<std::pair<int64_t, std::string>> group_data_;

    int selected_teacher_ = 0;
    std::vector<std::string> teacher_labels_;
    std::vector<std::pair<int64_t, std::string>> teacher_data_;
  };

}