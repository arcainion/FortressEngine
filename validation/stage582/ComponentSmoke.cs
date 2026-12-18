using System;
using System.Linq;
using System.Reflection;
using FortressEngine;
using Scheduler=FortressEngine.AutomaticConstructionScheduler;
using Projects=FortressEngine.ConstructionProjects;

// Drive the actual Unity component methods from a .NET host with local
// lifecycle stand-ins. All simulation and persistence operations are native.
static class ComponentSmoke {
 static void Check(bool ok,string label){if(!ok)throw new Exception("component: "+label);}
 static void Invoke(FortressSimulation sim,string name){
  typeof(FortressSimulation).GetMethod(name,BindingFlags.Instance|BindingFlags.NonPublic).Invoke(sim,null);
 }
 static void NoWorld(FortressSimulation sim){
  uint id=999;
  Check(sim.EnableConstructionProjects()==-1&&sim.EnableAutomaticSharedStaging()==-1&&sim.ConfigureAutomaticSharedScheduler(1,128,16384)==-1&&
        sim.SetAutomaticSharedLifecycle(true)==-1&&sim.EnqueueSharedGroup(1,new uint[]{2429},new uint[]{2430},new[]{Projects.Recipe.Wall},null,ref id)==-1&&id==999&&
        sim.CancelSharedGroup(1)==-1&&sim.MigrateCompletedSharedStaging(1,2428)==-1,"no-world mutations");
  Check(sim.ReadAutomaticSharedPolicy(out var p)==-1&&p==null&&sim.ListSharedRequests(0,out var ids)==-1&&ids==null&&sim.ReadSharedRequest(1,out var r)==-1&&r==null,"no-world outputs");
 }
 static void SaveRejected(FortressSimulation sim){
  bool rejected=false;try{sim.SaveState();}catch(Exception){rejected=true;}Check(rejected,"save without world");
 }
 public static void Run(byte[] prepared){
  if(!Scheduler.Supported)return;
  var fresh=new FortressSimulation();int freshEvents=0;fresh.SnapshotChanged+=()=>++freshEvents;
  try{
   NoWorld(fresh);SaveRejected(fresh);
   Invoke(fresh,"Start");Check(fresh.enabled&&freshEvents==1&&fresh.ReadAutomaticSharedPolicy(out var p)==0&&!p.SharedEnabled&&p.Tick==0,"ordinary start");
   var initial=fresh.SaveState();Invoke(fresh,"Start");Check(freshEvents==1&&fresh.SaveState().SequenceEqual(initial),"duplicate start");
   Check(fresh.EnableAutomaticSharedStaging()==-2&&freshEvents==1,"missing prerequisites");
  }finally{Invoke(fresh,"OnDestroy");}
  NoWorld(fresh);SaveRejected(fresh);Check(!fresh.LoadState(prepared),"destroyed load");
  Invoke(fresh,"Start");Invoke(fresh,"OnDestroy");Check(freshEvents==1,"destroyed start/double destruction");

  var sim=new FortressSimulation();int events=0;sim.SnapshotChanged+=()=>{
   ++events;Check(sim.ReadAutomaticSharedPolicy(out var p)==0&&p.Tick==sim.Stats.tick,"refresh policy/stats coherence");
   Check(sim.Layer.Length==sim.Width*sim.Height&&sim.Dwarves.Length==8,"refresh array geometry");
  };
  try{
   // Load before Start: the owned world must not be replaced or leaked.
   Check(sim.LoadState(prepared)&&events==1&&sim.WorldGeneration==1&&sim.Width==24&&sim.Height==24&&sim.Levels==8,"pre-start load");
   Invoke(sim,"Start");Check(events==1&&sim.SaveState().SequenceEqual(prepared),"start preserves preloaded world");
   Check(sim.EnableConstructionProjects()==0&&events==2&&sim.EnableAutomaticSharedStaging()==0&&events==3,"explicit enable");
   var origin=sim.BeginReplay();uint id=999,peer=999,other=999,cancelled=999;
   uint[] t={2395},s={2396};var recipe=new[]{Projects.Recipe.Wall};
   Check(sim.EnqueueSharedGroup(200,t,new uint[0],recipe,null,ref id)==-1&&id==999&&events==3,"bad enqueue no refresh");
   Check(sim.EnqueueSharedGroup(200,t,s,recipe,null,ref id)==0&&id==1&&events==4,"first");
   Check(sim.EnqueueSharedGroup(190,new uint[]{2397},s,recipe,null,ref peer)==0&&peer==2&&events==5,"peer");
   Check(sim.EnqueueSharedGroup(100,new uint[]{2429},new uint[]{2430},recipe,null,ref other)==0&&other==3&&events==6,"independent");
   Check(sim.EnqueueSharedGroup(0,new uint[]{2379},new uint[]{2380},recipe,null,ref cancelled)==0&&cancelled==4&&events==7,"cancel candidate");
   Check(sim.CancelSharedGroup(cancelled)==0&&events==8&&sim.ReadSharedRequest(4,out var record)==0&&record.State==Scheduler.RequestState.Cancelled,"cancel");
   Check(sim.CancelSharedGroup(cancelled)==-2&&sim.MigrateCompletedSharedStaging(1,2394)==-2&&events==8,"semantic rejects");
   Check(sim.ConfigureAutomaticSharedScheduler(1,128,16384)==0&&events==9&&sim.SetAutomaticSharedLifecycle(true)==0&&events==10,"policy mutations");
   Check(sim.ListSharedRequests(0,out var ids)==0&&ids.SequenceEqual(new uint[]{1,2,3,4})&&events==10,"non-mutating queries");
   Check(sim.SupplyStructuralItem(4,1,1,4)==0&&sim.SupplyStructuralItem(4,2,1,4)==0&&sim.SupplyStructuralItem(4,3,1,4)==0&&events==13,"explicit supply");
   // Drive Update through deterministic simulated frame duration. Verify
   // ownership after a failed load, successful load and a resumed step.
   UnityEngine.Time.unscaledDeltaTime=0.101f;
   Invoke(sim,"Update");Check(sim.Stats.tick==1&&events==14,"first update");
   Check(sim.ReadSharedRequest(1,out var beforeLoad)==0,"request before load");
   var saved=sim.SaveState();var journal=sim.CopyJournal();var generation=sim.WorldGeneration;
   Check(!sim.LoadState(new byte[]{1,2,3})&&events==14&&generation==sim.WorldGeneration&&sim.SaveState().SequenceEqual(saved),"failed load no publication");
   var replay=Native.df_replay(origin,(uint)origin.Length,journal,journal.Length,1);Check(replay!=IntPtr.Zero,"replay");
   try{var b=new byte[saved.Length];Check(Native.df_save(replay,b,(uint)b.Length)==0&&b.SequenceEqual(saved),"replay bytes");}finally{Native.df_destroy(replay);}
   Check(sim.LoadState(saved)&&events==15&&sim.WorldGeneration==generation+1&&sim.SaveState().SequenceEqual(saved),"successful load publication");
   Check(sim.ReadAutomaticSharedPolicy(out var p)==0&&p.Tick==1&&p.Lifecycle&&sim.ReadSharedRequest(1,out var req)==0&&req.State==beforeLoad.State&&req.Stage==beforeLoad.Stage&&req.Target==beforeLoad.Target,"loaded policy and lease");
   sim.SetPaused(true);Invoke(sim,"Update");Check(sim.Stats.tick==1&&events==15,"paused update");
   sim.SetPaused(false);Invoke(sim,"Update");Check(sim.Stats.tick==2&&events==16,"resumed step");
   Check(sim.ConfigureAutomaticSharedScheduler(0,0,0)==0&&events==17&&sim.ReadAutomaticSharedPolicy(out p)==0&&!p.Lifecycle&&p.Period==0,"disable refresh");
  }finally{Invoke(sim,"OnDestroy");}
  NoWorld(sim);SaveRejected(sim);Check(!sim.LoadState(prepared),"post-destroy load");
  Invoke(sim,"Update");Invoke(sim,"OnDestroy");Check(events==17,"destroyed update/double destruction");
  Console.WriteLine("PASS Stage582 managed component lifecycle start=PASS preload=PASS refresh=PASS failed_load=PASS reload=PASS replay=PASS destroy=PASS");
 }
}
