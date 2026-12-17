#pragma once

#include "demo/presets/catalog.h"
#include "system.h"
#include "workspace.h"

#include <functional>
#include <string_view>

namespace Physix::Render
{
    using preset_info = Physix::Demo::PresetInfo;

    /** @brief Initializes SDL, opens the first workspace, and runs the workspace event loop. */
    int run_workspace_app(const std::function<std::unique_ptr<Workspace>()>& open_workspace);

    int run_physix_app(System<double> system, std::string_view title  = {});

    int run_physix_app(const preset_info&);
}
