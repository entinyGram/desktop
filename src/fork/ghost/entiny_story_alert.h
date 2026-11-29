#pragma once

namespace Media::View {
struct OpenRequest;
} // namespace Media::View

namespace Entiny::Ghost {

[[nodiscard]] bool HoldsStory(const Media::View::OpenRequest &request);

} // namespace Entiny::Ghost
