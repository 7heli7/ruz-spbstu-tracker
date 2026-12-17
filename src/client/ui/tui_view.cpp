#include <client/ui/tui_view.hpp>

#include <algorithm>
#include <ftxui/component/event.hpp>

namespace client {

  using namespace ftxui;

  TuiView::TuiView(std::shared_ptr<ClientController> controller) :
    controller_(std::move(controller)),
    screen_(ScreenInteractive::Fullscreen()) {

    controller_->set_on_state_changed([this]() {
      screen_.PostEvent(Event::Custom);
    });

    sync_menus();
  }

  void TuiView::sync_menus() {
    auto state = controller_->get_state();
    
    fav_items_ = state.favorites;
    fav_labels_.clear();
    for (const auto& fav : fav_items_) {
      fav_labels_.push_back(fav.object.name + " (" + (fav.type == "teacher" ? "Преп" : "Гр") + ")");
    }
    if (fav_labels_.empty()) {
      fav_labels_.push_back("(Избранное пусто)");
    }
    if (selected_fav_ >= static_cast<int>(fav_labels_.size())) {
      selected_fav_ = 0;
    }

    group_data_.clear();
    group_labels_.clear();
    for (const auto& fac : state.faculties) {
      for (const auto& grp : fac.groups) {
        group_data_.push_back({grp.id, grp.name});
        group_labels_.push_back(grp.name + " [" + fac.faculty.abbr + ", курс " + std::to_string(grp.level) + "]");
      }
    }
    if (group_labels_.empty()) {
      group_labels_.push_back("(Загрузка каталога групп...)");
    }
    if (selected_group_ >= static_cast<int>(group_labels_.size())) {
      selected_group_ = 0;
    }

    teacher_data_.clear();
    teacher_labels_.clear();
    for (const auto& tch : state.teachers) {
      teacher_data_.push_back({tch.id, tch.full_name});
      teacher_labels_.push_back(tch.full_name + (tch.chair.empty() ? "" : (" — " + tch.chair)));
    }
    if (teacher_labels_.empty()) {
      teacher_labels_.push_back("(Загрузка каталога преп...)");
    }
    if (selected_teacher_ >= static_cast<int>(teacher_labels_.size())) {
      selected_teacher_ = 0;
    }
  }

  Element TuiView::render_lesson(const common::LessonItem& lesson, bool is_important) {
    std::string time_str = lesson.time_start + " - " + lesson.time_end;
    std::string type_str = lesson.typeObj.has_value() ? ("[" + lesson.typeObj->abbr + "] ") : "";

    std::string rooms_str;
    for (size_t i = 0; i < lesson.auditories.size(); ++i) {
      if (i > 0) rooms_str += ", ";
      rooms_str += lesson.auditories[i].name;
      if (lesson.auditories[i].building.has_value()) {
        rooms_str += " (" + lesson.auditories[i].building->name + ")";
      }
    }

    std::string teachers_str;
    for (size_t i = 0; i < lesson.teachers.size(); ++i) {
      if (i > 0) teachers_str += ", ";
      teachers_str += lesson.teachers[i].full_name;
    }

    auto subject_el = text((is_important ? "★ " : "  ") + type_str + lesson.subject) | bold;
    if (is_important) {
      subject_el = subject_el | color(Color::Gold1);
    } else {
      subject_el = subject_el | color(Color::White);
    }

    auto content = vbox({
        hbox({
            text(time_str) | bold | color(Color::Cyan),
            separator(),
            subject_el,
        }),
        hbox({
            text("   Ауд: ") | dim,
            text(rooms_str.empty() ? "—" : rooms_str) | color(Color::GrayLight),
            text("  |  Преп: ") | dim,
            text(teachers_str.empty() ? "—" : teachers_str) | color(Color::GrayLight),
        }),
    });

    if (is_important) {
      return content | borderLight | color(Color::Gold1);
    }
    return content;
  }

  Element TuiView::render_day(const common::DaySchedule& day) {
    static const char* weekday_names[] = {
        "", "ПОНЕДЕЛЬНИК", "ВТОРНИК", "СРЕДА", "ЧЕТВЕРГ", "ПЯТНИЦА", "СУББОТА", "ВОСКРЕСЕНЬЕ"};

    std::string day_title = (day.weekday >= 1 && day.weekday <= 7)
                                ? weekday_names[day.weekday]
                                : ("День " + std::to_string(day.weekday));
    day_title += " (" + day.date + ")";

    Elements lesson_elements;
    if (day.lessons.empty()) {
      lesson_elements.push_back(text("  Нет занятий") | dim);
    } else {
      for (const auto& lesson : day.lessons) {
        bool important = controller_->is_lesson_important(lesson);
        lesson_elements.push_back(render_lesson(lesson, important));
      }
    }

    return vbox({
        text(day_title) | bold | color(Color::YellowLight),
        separator(),
        vbox(std::move(lesson_elements)),
    }) | border | flex;
  }

  Component TuiView::create_header_component() {
    auto btn_prev = Button(" < Пред. неделя ", [this]() { controller_->prev_week(); });
    auto btn_curr = Button(" Текущая ", [this]() { controller_->reset_to_current_week(); });
    auto btn_next = Button(" След. неделя > ", [this]() { controller_->next_week(); });
    auto btn_sync = Button(" ↻ Обновить ", [this]() { controller_->reload_current_schedule(); });

    auto nav_buttons = Container::Horizontal({btn_prev, btn_curr, btn_next, btn_sync});

    return Renderer(nav_buttons, [this, nav_buttons]() {
      auto state = controller_->get_state();

      std::string week_title = "Неделя: (текущая)";
      if (state.current_schedule.has_value()) {
        const auto& w = state.current_schedule->week;
        week_title = "Неделя: " + w.date_start + " — " + w.date_end +
                     (w.is_odd ? " [нечётная]" : " [чётная]");
      }

      std::string target_title = state.active_target_name.empty()
                                     ? "Объект не выбран"
                                     : (state.active_target_name + " (" +
                                        (state.active_target_type == "teacher" ? "Преподаватель" : "Группа") + ")");

      return vbox({
          hbox({
              text(" RUZ SPbSTU Tracker ") | bold | color(Color::Cyan),
              text(" | Пользователь: ") | dim,
              text(state.username) | bold,
              text(" | Статус: ") | dim,
              text(state.is_loading ? "Загрузка..." : state.status_message) |
                  color(state.is_loading ? Color::Yellow : Color::Green),
              filler(),
              text("[1] Расписание  [2] Каталог  [ [ / ] ] Недели  [R] Обновить  [Q] Выход ") | dim,
          }),
          separator(),
          hbox({
              vbox({
                  text(target_title) | bold | color(Color::Green),
                  text(week_title) | dim,
              }),
              filler(),
              nav_buttons->Render(),
          }),
      });
    });
  }

  Component TuiView::create_schedule_tab() {
    MenuOption fav_option;
    fav_option.on_enter = [this]() {
      if (selected_fav_ >= 0 && selected_fav_ < static_cast<int>(fav_items_.size())) {
        const auto& item = fav_items_[selected_fav_];
        controller_->select_target(item.type, item.object.id, item.object.name);
      }
    };
    auto fav_menu = Menu(&fav_labels_, &selected_fav_, fav_option);

    auto btn_remove_fav = Button(" [X] Удалить выбранное ", [this]() {
      if (selected_fav_ >= 0 && selected_fav_ < static_cast<int>(fav_items_.size())) {
        controller_->remove_favorite(fav_items_[selected_fav_].id);
      }
    });

    auto btn_toggle_important = Button(" [*] Отметить/снять важность первого занятия ", [this]() {
      auto state = controller_->get_state();
      if (state.current_schedule.has_value() && !state.current_schedule->days.empty()) {
        for (const auto& day : state.current_schedule->days) {
          if (!day.lessons.empty()) {
            controller_->toggle_important_lesson(day.lessons.front());
            break;
          }
        }
      }
    });

    auto left_controls = Container::Vertical({
        fav_menu,
        Container::Horizontal({btn_remove_fav, btn_toggle_important}),
    });

    return Renderer(left_controls, [this, left_controls, fav_menu, btn_remove_fav, btn_toggle_important]() {
      sync_menus();
      auto state = controller_->get_state();

      auto left_panel = vbox({
          text(" ИЗБРАННОЕ (Enter - открыть) ") | bold | color(Color::YellowLight),
          separator(),
          fav_menu->Render() | vscroll_indicator | frame | flex,
          separator(),
          hbox({btn_remove_fav->Render(), btn_toggle_important->Render()}) | center,
      }) | size(WIDTH, GREATER_THAN, 32) | border;

      Elements days_elements;
      if (!state.current_schedule.has_value() || state.current_schedule->days.empty()) {
        if (state.is_loading) {
          days_elements.push_back(text("Загрузка расписания...") | dim | center);
        } else {
          days_elements.push_back(text("Нет данных расписания. Выберите группу в каталоге.") | dim | center);
        }
      } else {
        for (const auto& day : state.current_schedule->days) {
          days_elements.push_back(render_day(day));
        }
      }

      auto right_panel = vbox(std::move(days_elements)) | flex | yframe;

      return hbox({
          left_panel,
          right_panel | flex,
      });
    });
  }

  Component TuiView::create_catalog_tab() {
    static const std::vector<std::string> catalog_tabs = {" Учебные группы ", " Преподаватели "};
    auto tab_toggle = Toggle(&catalog_tabs, &catalog_type_);

    auto group_menu = Menu(&group_labels_, &selected_group_);
    auto teacher_menu = Menu(&teacher_labels_, &selected_teacher_);

    auto list_switcher = Container::Tab({group_menu, teacher_menu}, &catalog_type_);

    auto btn_add_fav = Button(" ⭐ Добавить в избранное ", [this]() {
      if (catalog_type_ == 0) {
        if (selected_group_ >= 0 && selected_group_ < static_cast<int>(group_data_.size())) {
          controller_->add_favorite("group", group_data_[selected_group_].first);
        }
      } else {
        if (selected_teacher_ >= 0 && selected_teacher_ < static_cast<int>(teacher_data_.size())) {
          controller_->add_favorite("teacher", teacher_data_[selected_teacher_].first);
        }
      }
    });

    auto btn_view_sched = Button(" 📅 Открыть расписание ", [this]() {
      if (catalog_type_ == 0) {
        if (selected_group_ >= 0 && selected_group_ < static_cast<int>(group_data_.size())) {
          controller_->select_target("group", group_data_[selected_group_].first, group_data_[selected_group_].second);
          active_tab_ = 0;
        }
      } else {
        if (selected_teacher_ >= 0 && selected_teacher_ < static_cast<int>(teacher_data_.size())) {
          controller_->select_target("teacher", teacher_data_[selected_teacher_].first, teacher_data_[selected_teacher_].second);
          active_tab_ = 0;
        }
      }
    });

    auto action_buttons = Container::Horizontal({btn_add_fav, btn_view_sched});

    auto catalog_container = Container::Vertical({
        tab_toggle,
        list_switcher,
        action_buttons,
    });

    return Renderer(catalog_container, [this, catalog_container, tab_toggle, list_switcher, action_buttons]() {
      sync_menus();

      return vbox({
          tab_toggle->Render() | center,
          separator(),
          list_switcher->Render() | vscroll_indicator | frame | flex | border,
          separator(),
          action_buttons->Render() | center,
      }) | flex;
    });
  }

  void TuiView::run() {
    auto header = create_header_component();
    auto schedule_tab = create_schedule_tab();
    auto catalog_tab = create_catalog_tab();

    auto tab_content = Container::Tab({schedule_tab, catalog_tab}, &active_tab_);

    auto main_container = Container::Vertical({
        header,
        tab_content,
    });

    auto main_renderer = Renderer(main_container, [header, tab_content]() {
      return vbox({
          header->Render(),
          tab_content->Render() | flex,
      });
    });

    auto global_handler = CatchEvent(main_renderer, [this](Event event) {
      if (event == Event::Character('q') || event == Event::Character('Q') || event == Event::Escape) {
        screen_.ExitLoopClosure()();
        return true;
      }
      if (event == Event::Character('1')) {
        active_tab_ = 0;
        return true;
      }
      if (event == Event::Character('2')) {
        active_tab_ = 1;
        return true;
      }
      if (event == Event::Character('[') || event == Event::Character('{')) {
        controller_->prev_week();
        return true;
      }
      if (event == Event::Character(']') || event == Event::Character('}')) {
        controller_->next_week();
        return true;
      }
      if (event == Event::Character('r') || event == Event::Character('R')) {
        controller_->reload_current_schedule();
        return true;
      }
      return false;
    });

    screen_.Post([this]() {
      controller_->start();
      controller_->refresh_data();
    });

    screen_.Loop(global_handler);
  }

}