#pragma once

#include "workspace.h"

#include <functional>

namespace Physix::Render
{
    /** @brief Initializes SDL, opens the first workspace, and runs the workspace event loop. */
    int run_workspace_app(const std::function<std::unique_ptr<Workspace>()>& open_workspace);
}
