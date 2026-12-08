#pragma once

#include "esphome/components/button/button.h"
#include "palazzetti.h"

namespace esphome::palazzetti {

/** Read-only diagnostic button; it only schedules the next identity read. */
class RefreshIdentityButton final : public button::Button {
 public:
  explicit RefreshIdentityButton(PalazzettiComponent *parent) : parent_(parent) {}

 protected:
  void press_action() override { this->parent_->request_identity_refresh(); }
  PalazzettiComponent *parent_;
};

}  // namespace esphome::palazzetti
