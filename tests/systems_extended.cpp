#include "test_support.hpp"
#include "core.hpp"
using namespace lapCore;
using namespace lap_test;
namespace {
#if LAP_INCLUDE_SCRIPT_SYSTEM
void script_removal(){Scene s(nullptr);auto o=s.AddObject(HASH_ID("script"));auto& script=s.AddElement<ELEMENTS::Script>(o);auto create=HASH_ID("create"),destroy=HASH_ID("destroy"),update=HASH_ID("update");script.onCreateFunctions.push_back(create);script.onDestroyFunctions.push_back(destroy);script.onUpdateFunctions.push_back(update);int d=0,u=0;EventRegistry::Connect<>(&s,create,[&](Scene*){s.RemoveObject(o);});EventRegistry::Connect<>(&s,destroy,[&](Scene*){++d;});EventRegistry::Connect<float>(&s,update,[&](Scene*,float){++u;});auto* sys=s.AddSystem<SYSTEMS::ScriptSystem>(0);sys->Update(.1f);CHECK(d==1 && u==0 && !s.objects.valid(o));}
void script_basic(){Scene s(nullptr);auto o=s.AddObject(HASH_ID("script"));auto& script=s.AddElement<ELEMENTS::Script>(o);auto create=HASH_ID("create"),update=HASH_ID("update");script.onCreateFunctions.push_back(create);script.onUpdateFunctions.push_back(update);int c=0,u=0;EventRegistry::Connect<>(&s,create,[&](Scene*){++c;});EventRegistry::Connect<float>(&s,update,[&](Scene*,float dt){CHECK(near(dt,.1));++u;});auto* sys=s.AddSystem<SYSTEMS::ScriptSystem>(0);sys->Update(.1f);sys->Update(.1f);CHECK(c==1 && u==2);}
#endif
#if LAP_INCLUDE_PHYSICS_SYSTEM
void physics_basic(){Scene s(nullptr);auto o=s.AddObject(HASH_ID("body"));auto& p=s.AddElement<ELEMENTS::Physics2D>(o);p.bodyDef=b2DefaultBodyDef();p.bodyDef.type=b2_dynamicBody;p.shapeDef=b2DefaultShapeDef();p.polygon=b2MakeBox(0.5f,0.5f);s.AddElement<ELEMENTS::Transform2D>(o);auto* sys=s.AddSystem<SYSTEMS::PhysicsSystem>(0);CHECK(b2Body_IsValid(sys->bodyMap.at(o)));for(int i=0;i<10;++i)sys->Update(1.f/60);auto pos=b2Body_GetPosition(sys->bodyMap.at(o));auto* tr=s.FindElement<ELEMENTS::Transform2D>(o);CHECK(near(tr->position.x,pos.x) && near(tr->position.y,pos.y));}
void physics_remove(){Scene s(nullptr);auto o=s.AddObject(HASH_ID("body"));auto& p=s.AddElement<ELEMENTS::Physics2D>(o);p.bodyDef=b2DefaultBodyDef();p.bodyDef.type=b2_dynamicBody;p.shapeDef=b2DefaultShapeDef();p.polygon=b2MakeBox(.5f,.5f);auto* sys=s.AddSystem<SYSTEMS::PhysicsSystem>(0);auto id=sys->bodyMap.at(o);CHECK(s.RemoveObject(o));sys->Update(1.f/60);CHECK(!b2Body_IsValid(id));CHECK(!sys->bodyMap.contains(o));}
void physics_add(){Scene s(nullptr);auto* sys=s.AddSystem<SYSTEMS::PhysicsSystem>(0);auto o=s.AddObject(HASH_ID("body"));auto& p=s.AddElement<ELEMENTS::Physics2D>(o);p.bodyDef=b2DefaultBodyDef();p.bodyDef.type=b2_dynamicBody;p.shapeDef=b2DefaultShapeDef();p.polygon=b2MakeBox(.5f,.5f);s.AddElement<ELEMENTS::Transform2D>(o);sys->Update(1.f/60);CHECK(sys->bodyMap.contains(o));CHECK(b2Body_IsValid(sys->bodyMap.at(o)));}
#endif
#if LAP_INCLUDE_GUI_SYSTEM
void gui_layout(){Project p;World w(nullptr,p);Scene s(&w);w.window.logical_resolution={800,600};auto o=s.AddObject(HASH_ID("frame"));auto& frame=s.AddElement<ELEMENTS::UIFrame>(o);frame.transform.position.scale={.5f,.5f};frame.transform.size.offset={100,50};frame.transform.anchor.scale={.5f,.5f};frame.transform.dirty=true;auto* gui=s.AddSystem<SYSTEMS::GUISystem>(0);gui->ResolveDirtyTransforms();auto r=frame.transform.absoluteRect;CHECK(near(r.x,350) && near(r.y,275) && near(r.width,100) && near(r.height,50));}
#endif
}
int main(int argc,char** argv){return run(argc,argv,{
#if LAP_INCLUDE_SCRIPT_SYSTEM
{"script_basic",script_basic},{"script_removal",script_removal},
#endif
#if LAP_INCLUDE_PHYSICS_SYSTEM
{"physics_basic",physics_basic},{"physics_remove",physics_remove},{"physics_add",physics_add},
#endif
#if LAP_INCLUDE_GUI_SYSTEM
{"gui_layout",gui_layout},
#endif
});}
