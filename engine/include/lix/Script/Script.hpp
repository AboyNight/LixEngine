#pragma once

#include <functional>
#include <memory>
#include <string>
#include <unordered_map>

namespace lix {

class World;
using Entity = unsigned int;

namespace scene {

// Base class for gameplay scripts. Override the callbacks you need and register
// the class with LIX_REGISTER_SCRIPT("MyScript", MyScript).
class Script {
public:
    virtual ~Script() = default;

    virtual void onStart(World&, Entity) {}
    virtual void onUpdate(World&, Entity, float /*deltaTime*/) {}
    virtual void onDestroy(World&, Entity) {}
    virtual void onCollision(World&, Entity /*self*/, Entity /*other*/) {}
};

using ScriptFactory = std::function<std::shared_ptr<Script>()>;

class ScriptRegistry {
public:
    static ScriptRegistry& get() {
        static ScriptRegistry s;
        return s;
    }

    void registerScript(const std::string& name, ScriptFactory factory) {
        m_factories[name] = std::move(factory);
    }

    std::shared_ptr<Script> create(const std::string& name) const {
        auto it = m_factories.find(name);
        if (it == m_factories.end()) return nullptr;
        return it->second();
    }

    const std::unordered_map<std::string, ScriptFactory>& all() const { return m_factories; }

private:
    std::unordered_map<std::string, ScriptFactory> m_factories;
};

} // namespace scene
} // namespace lix

#define LIX_SCRIPT_CAT_IMPL(a, b) a##b
#define LIX_SCRIPT_CAT(a, b) LIX_SCRIPT_CAT_IMPL(a, b)

// Registers a script class defined in namespace lix (unqualified class name).
#define LIX_REGISTER_SCRIPT(NAME, CLASS)                                                   \
    static bool LIX_SCRIPT_CAT(s_lixScriptReg_, __LINE__) = [] {                           \
        ::lix::scene::ScriptRegistry::get().registerScript(                                \
            NAME, [] { return std::static_pointer_cast<::lix::scene::Script>(              \
                             std::make_shared<::lix::CLASS>()); });                        \
        return true;                                                                       \
    }();
