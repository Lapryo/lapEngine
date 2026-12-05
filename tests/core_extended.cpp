#include "test_support.hpp"
#include "core.hpp"
#include "event.hpp"
#include "actionmap.hpp"
#include "project/deserializer.hpp"
#include "json/structs/raylib.hpp"
#include <type_traits>
using namespace lapCore;
using namespace lap_test;
namespace
{
    Object
    add(Scene& s, const char* n, Object p = entt::null, int i = -1)
    {
        return s.AddObject(HASH_ID(n), p == entt::null ? s.root : p, i);
    }
    void
    indices(Scene& s, Object parent)
    {
        auto* p = s.GetObject(parent);
        CHECK(p);
        for (auto [i, c] : p->children)
        {
            auto* d = s.GetObject(c);
            CHECK(d);
            CHECK(d->parent == parent);
            CHECK(d->index == static_cast<int>(i));
        }
    }
    void
    hierarchy()
    {
        Scene s(nullptr);
        auto a = add(s, "a"), b = add(s, "b"), c = add(s, "c", a);
        CHECK(s.GetChildren(s.root) == std::vector<Object>({a, b}));
        CHECK(s.FindFirstChild(a, HASH_ID("c")) == c);
        CHECK(s.FindFirstObject(HASH_ID("c")) == c);
        CHECK(s.FindObjects(HASH_ID("a")).size() == 1);
        CHECK(s.FindChild(a, 0) == c);
        CHECK(s.FindChild(a, 1) == entt::null);
        indices(s, s.root);
        indices(s, a);
    }
    void
    insert()
    {
        Scene s(nullptr);
        auto a = add(s, "a"), b = add(s, "b");
        auto c = add(s, "c", s.root, 0);
        CHECK(s.GetChildren(s.root) == std::vector<Object>({c, a, b}));
        indices(s, s.root);
    }
    void
    shift()
    {
        using ETYPES::ShiftMode;
        std::map<unsigned, int> a = {{0, 10}, {1, 11}, {4, 14}};
        EUTIL::ShiftMap(a, ShiftMode::CLUMPING, 0, 99);
        CHECK(a ==
              std::map<unsigned, int>({{0, 99}, {1, 10}, {2, 11}, {4, 14}}));
        EUTIL::ShiftMap(a, ShiftMode::SUBSEQUENT, 1, 0, false);
        CHECK(a == std::map<unsigned, int>({{0, 99}, {1, 11}, {3, 14}}));
    }
    void
    delete_leaf()
    {
        Scene s(nullptr);
        auto a = add(s, "a"), b = add(s, "b"), c = add(s, "c");
        CHECK(s.RemoveObject(a));
        CHECK(!s.objects.valid(a));
        CHECK(s.GetChildren(s.root) == std::vector<Object>({b, c}));
        indices(s, s.root);
    }
    void
    delete_tree()
    {
        Scene s(nullptr);
        auto a = add(s, "a"), b = add(s, "b", a), c = add(s, "c", a),
             d = add(s, "d", b);
        CHECK(s.RemoveObject(a));
        for (auto e : {a, b, c, d})
            CHECK(!s.objects.valid(e));
        CHECK(s.GetChildren(s.root).empty());
    }
    void
    root_protection()
    {
        Scene s(nullptr);
        CHECK(!s.RemoveObject(s.root));
        CHECK(s.objects.valid(s.root));
    }
    void
    reparent()
    {
        Scene s(nullptr);
        auto a = add(s, "a"), b = add(s, "b"), c = add(s, "c", a),
             d = add(s, "d", a);
        CHECK(s.ReparentObject(c, b));
        CHECK(s.GetChildren(a) == std::vector<Object>({d}));
        CHECK(s.GetChildren(b) == std::vector<Object>({c}));
        indices(s, a);
        indices(s, b);
    }
    void
    cycle()
    {
        Scene s(nullptr);
        auto a = add(s, "a"), b = add(s, "b", a);
        CHECK(!s.ReparentObject(a, b));
        CHECK(!s.ReparentObject(a, a));
        CHECK(!s.ReparentObject(s.root, b));
    }
    struct Custom
    {
        int x = 0;
    };
    void
    clone()
    {
        Scene s(nullptr);
        auto a = add(s, "a"), b = add(s, "b", a);
        s.AddElement<Custom>(a, Custom{7});
        s.AddElement<Custom>(b, Custom{8});
        ObjectData d{};
        d.id = HASH_ID("copy");
        d.parent = s.root;
        auto c = s.CloneObject(a, d);
        CHECK(c != a && c != entt::null);
        CHECK(s.FindElement<Custom>(c)->x == 7);
        auto child = s.FindFirstChild(c, HASH_ID("b"));
        CHECK(child != entt::null);
        CHECK(s.FindElement<Custom>(child)->x == 8);
        s.FindElement<Custom>(c)->x = 0;
        CHECK(s.FindElement<Custom>(a)->x == 7);
    }
    void
    clone_foreign()
    {
        Scene a(nullptr), b(nullptr);
        auto o = add(a, "a");
        a.AddElement<Custom>(o, Custom{7});
        ObjectData d{};
        d.id = HASH_ID("copy");
        d.parent = b.root;
        auto c = b.CloneObjectFromRegistry(o, a.objects, d);
        auto* data = b.FindElement<Custom>(c);
        CHECK(data && data->x == 7);
    }
    void
    missing_parent()
    {
        Scene s(nullptr);
        ProjectObjectData d{};
        d.name = "child";
        d.parent = "missing";
        d.index = -1;
        CHECK(s.AddObject(d) == entt::null);
        CHECK(s.GetChildren(s.root).empty());
    }
    void
    event_basic()
    {
        Scene s(nullptr);
        auto id = HASH_ID("test");
        int n = 0;
        EventRegistry::Connect<int>(&s, id,
                                    [&](Scene* owner, int v)
                                    {
                                        CHECK(owner == &s);
                                        n += v;
                                    });
        EventRegistry::Fire(&s, id, 3);
        CHECK(n == 3);
        EventRegistry::SetActive(&s, id, false);
        EventRegistry::Fire(&s, id, 3);
        CHECK(n == 3);
        EventRegistry::SetActive(&s, id, true);
        EventRegistry::Fire(&s, id, 2);
        CHECK(n == 5);
        EventRegistry::Disconnect(&s, id);
        EventRegistry::Fire(&s, id, 4);
        CHECK(n == 5);
    }
    void
    event_payload()
    {
        Scene s(nullptr);
        auto id = HASH_ID("payload");
        std::vector<std::string> seen;
        for (int i = 0; i < 2; ++i)
            EventRegistry::Connect<std::string>(
                &s, id, [&](Scene*, std::string v) { seen.push_back(v); });
        EventRegistry::Fire(&s, id, std::string("hello"));
        CHECK(seen == std::vector<std::string>({"hello", "hello"}));
    }
    void
    event_mutation()
    {
        Scene s(nullptr);
        auto id = HASH_ID("mutate");
        int a = 0, b = 0;
        EventRegistry::Connect<>(&s, id,
                                 [&](Scene*)
                                 {
                                     ++a;
                                     if (a == 1)
                                         for (int i = 0; i < 64; ++i)
                                             EventRegistry::Connect<>(
                                                 &s, id, [&](Scene*) { ++b; });
                                 });
        EventRegistry::Fire(&s, id);
        CHECK(a == 1 && b == 0);
        EventRegistry::Fire(&s, id);
        CHECK(a == 2 && b == 64);
    }
    void
    event_disconnect()
    {
        Scene s(nullptr);
        auto id = HASH_ID("disconnect");
        int n = 0;
        EventRegistry::Connect<>(&s, id,
                                 [&](Scene*)
                                 {
                                     ++n;
                                     EventRegistry::Disconnect(&s, id);
                                 });
        EventRegistry::Fire(&s, id);
        EventRegistry::Fire(&s, id);
        CHECK(n == 1);
    }
    void
    event_object_lifetime()
    {
        Scene s(nullptr);
        auto a = add(s, "a");
        int n = 0;
        EventRegistry::Connect<>(&s, a, [&](Scene*) { ++n; });
        EventRegistry::Fire(&s, a);
        CHECK(n == 1);
        CHECK(s.RemoveObject(a));
        EventRegistry::Fire(&s, a);
        CHECK(n == 1);
    }
    void
    event_snapshot_state()
    {
        Scene s(nullptr);
        auto id = HASH_ID("state");
        std::vector<int> seen;
        EventRegistry::Connect<>(&s, id, [&, n = 0](Scene*) mutable
                                 { seen.push_back(++n); });
        EventRegistry::Fire(&s, id);
        EventRegistry::Fire(&s, id);
        CHECK(seen == std::vector<int>({1, 2}));
    }
    void
    event_reconnect()
    {
        Scene s(nullptr);
        auto id = HASH_ID("reconnect");
        int old = 0, fresh = 0;
        EventRegistry::Connect<>(&s, id,
                                 [&](Scene*)
                                 {
                                     ++old;
                                     EventRegistry::Disconnect(&s, id);
                                     EventRegistry::Connect<>(
                                         &s, id, [&](Scene*) { ++fresh; });
                                 });
        EventRegistry::Connect<>(&s, id, [&](Scene*) { ++old; });
        EventRegistry::Fire(&s, id);
        CHECK(old == 2 && fresh == 0);
        EventRegistry::Fire(&s, id);
        CHECK(fresh == 1);
    }
    void
    resource_missing()
    {
        AssetStorage<int> a;
        throws([&] { (void)a.Get(123); });
        const auto& c = a;
        throws([&] { (void)c.Get(123); });
    }
    void
    clone_cycle()
    {
        Scene s(nullptr);
        auto a = add(s, "a"), b = add(s, "b", a);
        ObjectData d{};
        d.id = HASH_ID("copy");
        d.parent = b;
        CHECK(s.CloneObject(a, d) == entt::null);
        CHECK(s.GetChildren(b).empty());
    }
    void
    event_scene_lifetime()
    {
        int n = 0;
        auto id = HASH_ID("old");
        auto* s = new Scene(nullptr);
        EventRegistry::Connect<>(s, id, [&](Scene*) { ++n; });
        EventRegistry::Fire(s, id);
        CHECK(n == 1);
        delete s;
        CHECK(EventRegistry::eventCallbacks.empty());
        CHECK(EventRegistry::objEventCallbacks.empty());
    }
    void
    resource_basic()
    {
        int n = 0;
        {
            AssetStorage<int> store([&](int& v) { n += v; });
            auto h = HASH("test");
            auto id = store.Load(h, {2, "path"});
            CHECK(store.Has(id));
            CHECK(*store.GetAsset(id) == 2);
            CHECK(store.GetPath(id) == "path");
            store.Load(h, {3, "other"});
            CHECK(n == 3);
            CHECK(*store.GetAsset(id) == 2);
            store.Unload(id);
            CHECK(n == 5);
            CHECK(!store.Has(id));
            CHECK(!store.GetAsset(id));
            store.Unload(id);
            CHECK(n == 5);
        }
        CHECK(n == 5);
    }
    void
    resource_copy()
    {
        CHECK(!std::is_copy_constructible_v<AssetStorage<int>>);
        CHECK(!std::is_copy_assignable_v<AssetStorage<int>>);
    }
    void
    resource_type()
    {
        ResourceManager r;
        auto id = HASH_ID("custom");
        r.AddStorageToOthers<int>(id, [](int&) {});
        CHECK(r.GetStorageFromOthers<int>(id) != nullptr);
        CHECK(r.GetStorageFromOthers<float>(id) == nullptr);
    }
    void
    actions()
    {
        ActionMap a;
        auto id = HASH_ID("jump");
        a.RegisterAction("jump", id, {1, 2}, true,
                         ActionMap::InputType::KEYBOARD,
                         ActionMap::ControlType::BUTTON);
        CHECK(a.actions.size() == 1);
        auto& e = a.actions.at("jump");
        CHECK(e.eventID == id && e.sustain && e.active);
        CHECK(e.key.codes == std::vector<int>({1, 2}));
    }
    void
    world()
    {
        Project p;
        World w(nullptr, p);
        auto* a = new Scene(&w);
        a->id = HASH_ID("one");
        auto* b = new Scene(&w);
        b->id = HASH_ID("two");
        CHECK(w.AddScene(a) == a);
        CHECK(w.AddScene(b) == b);
        CHECK(w.AddScene(a) == a);
        CHECK(w.mainScene == a);
        auto o = add(*a, "retained");
        int n = 0;
        w.SwitchScene(b, [&] { ++n; });
        CHECK(w.mainScene == a && w.pendingScene == b);
        w.SetScene(b);
        CHECK(w.mainScene == b && n == 1);
        w.SwitchScene(a);
        w.SetScene(a);
        CHECK(w.mainScene == a && a->objects.valid(o));
        w.ClearScenes();
        CHECK(w.scenes.empty() && !w.mainScene && !w.pendingScene);
    }
    struct DummySystem : System
    {
        int* count;
        DummySystem(Scene* s, unsigned o, int* n) : System(o, s), count(n) {}
        void
        Update(float) override
        {
        }
        std::string
        GetName() const override
        {
            return "test";
        }
        void
        Disconnect() override
        {
            ++*count;
        }
    };
    void
    systems()
    {
        int n = 0;
        {
            Scene s(nullptr);
            auto* a = s.AddSystem<DummySystem>(0, &n);
            CHECK(s.FindSystem<DummySystem>() == a);
            s.AddSystem<DummySystem>(0, &n);
            CHECK(n == 1);
            CHECK(s.RemoveSystem<DummySystem>());
            CHECK(n == 2);
            CHECK(!s.RemoveSystem<DummySystem>());
            s.AddSystem<DummySystem>(-1, &n);
        }
        CHECK(n == 3);
    }
    void
    middleman()
    {
        RegisterDefaultStructs();
        auto* e = Middleman::TryGet("rl-camera-2d");
        CHECK(e);
        Camera2D cam{{3, 4}, {5, 6}, 7, 2};
        auto j = e->serialize(&cam, nullptr);
        Camera2D other{};
        e->deserialize(&other, j);
        CHECK(near(other.offset.x, 3) && near(other.target.y, 6) &&
              near(other.zoom, 2));
        auto data = e->create_project_data(j, "rl-camera-2d");
        CHECK(data && data->GetTypeID() == GetTypeID<Camera2D>());
        auto clone = data->Clone();
        static_cast<Camera2D*>(clone->GetRawData())->zoom = 5;
        CHECK(near(static_cast<Camera2D*>(data->GetRawData())->zoom, 2));
    }
    void
    project_metadata()
    {
        auto p = MakeProject({{"name", "name"}, {"version", "1.2.3"}});
        CHECK(p.name == "name");
        CHECK(p.version == "1.2.3");
    }
    void
    project_copy()
    {
        ProjectObjectData a{};
        a.name = "a";
        a.index = 1;
        a.object = static_cast<Object>(123);
        auto b = a;
        ProjectObjectData c{};
        c.object = static_cast<Object>(456);
        c = a;
        CHECK(b.object == c.object);
        CHECK(b.name == c.name && b.index == c.index);
    }
} // namespace
int
main(int argc, char** argv)
{
    return run(argc, argv,
               {{"hierarchy", hierarchy},
                {"insert", insert},
                {"shift", shift},
                {"delete_leaf", delete_leaf},
                {"delete_tree", delete_tree},
                {"root_protection", root_protection},
                {"reparent", reparent},
                {"cycle", cycle},
                {"clone", clone},
                {"clone_foreign", clone_foreign},
                {"missing_parent", missing_parent},
                {"event_basic", event_basic},
                {"event_payload", event_payload},
                {"event_mutation", event_mutation},
                {"event_disconnect", event_disconnect},
                {"event_object_lifetime", event_object_lifetime},
                {"event_scene_lifetime", event_scene_lifetime},
                {"resource_basic", resource_basic},
                {"resource_copy", resource_copy},
                {"resource_type", resource_type},
                {"actions", actions},
                {"world", world},
                {"systems", systems},
                {"middleman", middleman},
                {"project_metadata", project_metadata},
                {"project_copy", project_copy},
                {"event_snapshot_state", event_snapshot_state},
                {"event_reconnect", event_reconnect},
                {"resource_missing", resource_missing},
                {"clone_cycle", clone_cycle}});
}
