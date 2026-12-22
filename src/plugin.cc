#include "CoreModules/register_module.hh"
#include "stolper_recall.hh"

extern "C" __attribute__((visibility("default"))) void init() {
	using Module = StolperRecallModule;
	using Info = StolperRecallInfo;
	MetaModule::register_module<Module, Info>();
	MetaModule::register_context_menu<Module, Info>(&Module::menu_items, &Module::menu_changed);
}
