#pragma once

#include "esphome/core/helpers.h"

#include "esphome/components/button/button.h"
#include "../palazzetti.h"

namespace esphome::palazzetti {

/** Read-only diagnostic button; it only schedules the next identity read. */
class RefreshIdentityButton final : public button::Button, public Parented<PalazzettiComponent> {
 public:
  explicit RefreshIdentityButton(PalazzettiComponent *parent) : Parented(parent) {}

 protected:
  void press_action() override { this->parent_->request_identity_refresh(); }
};

}  // namespace esphome::palazzetti
