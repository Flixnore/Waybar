#include "ASlider.hpp"

#include <cmath>

#include "gtkmm/adjustment.h"
#include "gtkmm/enums.h"

namespace waybar {

ASlider::ASlider(const Json::Value& config, const std::string& name, const std::string& id)
    : AModule(config, name, id, false, false),
      vertical_(config_["orientation"].asString() == "vertical"),
      scale_(vertical_ ? Gtk::ORIENTATION_VERTICAL : Gtk::ORIENTATION_HORIZONTAL) {
  scale_.set_name(name);
  if (!id.empty()) {
    scale_.get_style_context()->add_class(id);
  }
  scale_.get_style_context()->add_class(MODULE_CLASS);
  event_box_.add(scale_);
  scale_.signal_value_changed().connect(sigc::mem_fun(*this, &ASlider::onValueChanged));
  // false = run before GTK's own scroll handler
  scale_.signal_scroll_event().connect(sigc::mem_fun(*this, &ASlider::onScroll), false);

  if (config_["min"].isUInt()) {
    min_ = config_["min"].asUInt();
  }

  if (config_["max"].isUInt()) {
    max_ = config_["max"].asUInt();
  }

  scale_.set_inverted(vertical_);
  scale_.set_draw_value(false);
  scale_.set_adjustment(Gtk::Adjustment::create(curr_, min_, max_ + 1, 1, 1, 1));
}

void ASlider::onValueChanged() {}

bool ASlider::onScroll(GdkEventScroll* e) {
  if (e->direction != GDK_SCROLL_SMOOTH) {
    return false;
  }

  // like the other modules: reverse-scrolling is not for mouse wheels
  GdkDevice* device = gdk_event_get_source_device((GdkEvent*)e);
  const bool is_mouse = device != nullptr && gdk_device_get_source(device) == GDK_SOURCE_MOUSE;
  if (!is_mouse && config_["reverse-scrolling"].asBool()) {
    e->delta_y = -e->delta_y;
  }

  // The sliders round down to whole numbers, so small steps up were lost and small steps down
  // counted double. Collect them until they make a whole step.
  scroll_rest_ += e->delta_y;
  e->delta_y = std::trunc(scroll_rest_);
  scroll_rest_ -= e->delta_y;
  return e->delta_y == 0 && e->delta_x == 0;
}

}  // namespace waybar