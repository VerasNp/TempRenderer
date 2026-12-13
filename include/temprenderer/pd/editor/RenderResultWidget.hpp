#pragma once
#include "temprenderer/pd/editor/IWidget.hpp"
#include <algorithm>
#include <functional>
#include <imgui.h>
#include <string>
#include <utility>

namespace temprenderer::pd::editor {
class RenderResultWidget : public IWidget {
public:
  void open() { isOpen_ = true; }

  void
  setOnPick(std::function<std::string(unsigned int, unsigned int)> onPick) {
    onPick_ = std::move(onPick);
  }

  void setTexture(unsigned int textureId, int width, int height) {
    textureId_ = textureId;
    width_ = width;
    height_ = height;
    selection_.clear();
  }

  void draw() override {
    if (!isOpen_)
      return;

    ImGui::SetNextWindowSize(ImVec2((float)width_, (float)height_),
                             ImGuiCond_FirstUseEver);
    if (ImGui::Begin("Render Result", &isOpen_)) {
      const ImVec2 available = ImGui::GetContentRegionAvail();
      if (available.x > 0.0F && available.y > 0.0F && width_ > 0 &&
          height_ > 0) {
        ImGui::Image(textureId_, available);
        const ImVec2 min = ImGui::GetItemRectMin();
        const ImVec2 max = ImGui::GetItemRectMax();
        if (onPick_ && ImGui::IsItemClicked(ImGuiMouseButton_Left)) {
          const ImVec2 mouse = ImGui::GetMousePos();
          pickPosition_ = {
              std::clamp((mouse.x - min.x) / (max.x - min.x), 0.0F, 1.0F),
              std::clamp((mouse.y - min.y) / (max.y - min.y), 0.0F, 1.0F)};
          const auto col =
              std::min(static_cast<unsigned int>(pickPosition_.x *
                                                 static_cast<float>(width_)),
                       static_cast<unsigned int>(width_ - 1));
          const auto row =
              std::min(static_cast<unsigned int>(pickPosition_.y *
                                                 static_cast<float>(height_)),
                       static_cast<unsigned int>(height_ - 1));
          selection_ = onPick_(col, row);
        }
        if (!selection_.empty()) {
          drawSelectionBubble(min, max);
        }
      }
    }
    ImGui::End();
  }

private:
  void drawSelectionBubble(const ImVec2 &min, const ImVec2 &max) const {
    constexpr float padding = 8.0F;
    constexpr float tail = 7.0F;
    constexpr float gap = 3.0F;
    const float wrapWidth = std::min(280.0F, max.x - min.x - 2.0F * padding);
    if (wrapWidth <= 0.0F) {
      return;
    }

    const ImVec2 textSize =
        ImGui::CalcTextSize(selection_.c_str(), nullptr, false, wrapWidth);
    const float width = std::min(textSize.x, wrapWidth) + 2.0F * padding;
    const float height = textSize.y + 2.0F * padding;
    if (height + tail + gap > max.y - min.y) {
      return;
    }

    const ImVec2 anchor(min.x + pickPosition_.x * (max.x - min.x),
                        min.y + pickPosition_.y * (max.y - min.y));
    const bool above = anchor.y - min.y >= height + tail + gap ||
                       anchor.y - min.y >= max.y - anchor.y;
    const float x = std::clamp(anchor.x - width * 0.5F, min.x, max.x - width);
    const float y = std::clamp(above ? anchor.y - height - tail - gap
                                     : anchor.y + tail + gap,
                               min.y, max.y - height);
    const float baseY = above ? y + height : y;
    const float halfTail = std::min(tail, width * 0.25F);
    const float baseX =
        std::clamp(anchor.x, x + halfTail, x + width - halfTail);
    const float tipY =
        std::clamp(anchor.y + (above ? -gap : gap), min.y, max.y);

    auto *drawList = ImGui::GetWindowDrawList();
    const ImU32 background = IM_COL32(26, 32, 40, 245);
    drawList->PushClipRect(min, max, true);
    const float tailOffset = above ? halfTail : -halfTail;
    drawList->AddTriangleFilled(ImVec2(baseX - tailOffset, baseY),
                                ImVec2(baseX + tailOffset, baseY),
                                ImVec2(anchor.x, tipY), background);
    drawList->AddRectFilled(ImVec2(x, y), ImVec2(x + width, y + height),
                            background, 6.0F);
    drawList->AddText(ImGui::GetFont(), ImGui::GetFontSize(),
                      ImVec2(x + padding, y + padding),
                      IM_COL32(255, 255, 255, 255), selection_.c_str(), nullptr,
                      wrapWidth);
    drawList->PopClipRect();
  }

  bool isOpen_ = false;
  unsigned int textureId_ = 0;
  int width_ = 0, height_ = 0;
  std::function<std::string(unsigned int, unsigned int)> onPick_;
  std::string selection_;
  ImVec2 pickPosition_{};
};
} // namespace temprenderer::pd::editor
