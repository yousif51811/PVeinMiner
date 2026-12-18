#include "pumpkin_api.hpp"
#include "config.hpp"
#include "veinminer.hpp"
#include <stdio.h>
#include <utility>

namespace api = pumpkin::plugin;

static wit::Task<std::expected<int32_t, api::command::CommandError>>
reload_config_command(api::command::CommandSender sender, api::server::Server,
                      api::command::ConsumedArgs) {
    if (veinminer::config.reload()) {
        sender.SendSystemMessage(api::text::TextComponent::Text("PVeinMiner config reloaded."));
        co_return 1;
    }
    sender.SendError(api::text::TextComponent::Text("PVeinMiner config reload failed."));
    co_return 0;
}

static wit::Task<void> register_reload_command(const api::context::Context &context) {
    constexpr std::string_view permission_name = "pveinminer:reload";
    auto permission = context.RegisterPermission({
        .node = wit::string::from_view(permission_name),
        .description = wit::string::from_view("Reload PVeinMiner configuration"),
        .default_ = {api::permission::PermissionDefault::Op{
            api::permission::PermissionLevel::kTwo}},
        .children = {},
    });
    if (!permission) {
        fprintf(stderr, "[PVeinMiner] Could not register reload permission\n");
        co_return;
    }

    constexpr std::string_view names[] = {"pveinminer"};
    api::command::Command command(names, "PVeinMiner commands");
    auto reload_node = api::command::CommandNode::Literal("reload");
    pumpkin::execute_with_handler(reload_node, reload_config_command);
    command.Then(std::move(reload_node));
    co_await context.RegisterCommand(std::move(command), wit::string::from_view(permission_name));
}

pumpkin::Metadata get_meta() {
    static constexpr std::string_view authors[] = {"Zerorifter"};
    static constexpr std::string_view permissions[] = {"fs.read.data", "fs.write.data"};
    return {
        .name = "pveinminer",
        .version = "0.2.0",
        .authors = authors,
        .description = "Mine the whole vein on mining a single ore to make mining more fun.",
        .permissions = permissions,
    };
}

wit::Task<std::expected<void, wit::string>> on_load(api::context::Context context) {
    veinminer::config.load(context);
    if (veinminer::config.debug()) {
        printf("[PVeinMiner] loaded!\n");
    }
    co_await register_reload_command(context);
    pumpkin::register_event(context, veinminer::on_block_break,
                            api::event::EventType::kBlockBreak,
                            api::event::EventPriority::kNormal, false);
    co_return {};
}

REGISTER_PUMPKIN_PLUGIN({
    .get_metadata = get_meta,
    .on_load = on_load,
})
