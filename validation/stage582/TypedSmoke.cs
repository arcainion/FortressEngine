using System;
using System.Linq;
using FortressEngine;
using Projects=FortressEngine.ConstructionProjects;
static class TypedSmoke {
 static void Check(bool ok,string what){if(!ok)throw new Exception(what);}
 static byte[] Save(IntPtr w){Check(Native.df_save_size(w,out uint n)==0,"save size");var b=new byte[n];Check(Native.df_save(w,b,n)==0,"save");return b;}
 static void SchedulerSmoke(IntPtr prepared){
  if(!AutomaticConstructionScheduler.Supported)return; // retain feature227 consumer compatibility
  var initial=Save(prepared);var w=Native.df_load(initial,(uint)initial.Length);Check(w!=IntPtr.Zero,"scheduler clone");
  try{
   Check(AutomaticConstructionScheduler.ReadPolicy(w,out var p)==0&&!p.SharedEnabled&&p.Period==0,"disabled default");
   Check(AutomaticConstructionScheduler.Configure(w,1,128,16384)==-2&&AutomaticConstructionScheduler.SetLifecycle(w,true)==-2,"prerequisites");
   Check(AutomaticConstructionScheduler.Enable(w)==0&&Native.df_journal_begin(w)==0,"shared enable");
   var origin=Save(w);uint id=999;
   var t=new uint[]{2429};var s=new uint[]{2430};var r=new Projects.Recipe[]{Projects.Recipe.Wall};
   Check(AutomaticConstructionScheduler.Enqueue(w,1,t,new uint[0],r,null,ref id)==-1&&id==999,"bad length");
   Check(AutomaticConstructionScheduler.Enqueue(w,1,t,s,r,null,ref id)==0&&id==1,"enqueue");
   Check(AutomaticConstructionScheduler.ListRequests(w,id,out var ids)==0&&ids.SequenceEqual(new uint[]{1}),"request list");
   Check(AutomaticConstructionScheduler.ReadRequest(w,1,out var req)==0&&req.State==AutomaticConstructionScheduler.RequestState.Queued,"queued");
   Check(AutomaticConstructionScheduler.Configure(w,1,0,128)==-1&&AutomaticConstructionScheduler.Configure(w,1,128,16384)==0&&AutomaticConstructionScheduler.SetLifecycle(w,true)==0,"configure");
   Check(Native.df_supply_structural_item(w,4,1,1,4)==0,"supply");
   uint ticks=0;while(ticks<500){Check(Projects.Read(w,id,out var state)==0,"project");if(state.Status==Projects.State.Completed)break;Check(Native.df_step(w,1)==0,"automatic step");++ticks;}
   Check(Projects.Read(w,id,out var complete)==0&&complete.Status==Projects.State.Completed&&complete.LiveMembers==1,"physical complete");
   Check(AutomaticConstructionScheduler.ReadPolicy(w,out p)==0&&p.Lifecycle&&p.Tick==ticks&&p.Period==1,"policy");
   var final=Save(w);var clone=Native.df_load(final,(uint)final.Length);Check(clone!=IntPtr.Zero,"load");
   try{Check(Save(clone).SequenceEqual(final)&&AutomaticConstructionScheduler.ReadPolicy(clone,out var cp)==0&&cp.Tick==ticks&&cp.Lifecycle,"cold policy");}finally{Native.df_destroy(clone);}
   int count=Native.df_journal_count(w);var cmds=new Native.Command[count];Check(Native.df_journal_copy(w,cmds,count)==count,"journal");
   var replay=Native.df_replay(origin,(uint)origin.Length,cmds,count,ticks);Check(replay!=IntPtr.Zero,"replay");
   try{Check(Save(replay).SequenceEqual(final),"replay bytes");}finally{Native.df_destroy(replay);}
   Check(AutomaticConstructionScheduler.Configure(w,0,0,0)==0&&AutomaticConstructionScheduler.ReadPolicy(w,out p)==0&&!p.Lifecycle&&p.Period==0,"disable");
   Console.WriteLine("PASS Stage582 managed automatic scheduler tick="+ticks+" default=PASS policy=PASS request=PASS completion=PASS replay=PASS");
  }finally{Native.df_destroy(w);}
 }
 static void Main(){
  Check(Projects.Supported&&Native.df_feature_version()>=227,"feature");
  var cfg=new Native.Config{width=24,height=24,levels=8,dwarves=8,seed=42};
  var w=Native.df_create(ref cfg);Check(w!=IntPtr.Zero,"world");
  try{
   foreach(var name in new string[] {"df_enable_populated_structural","df_enable_incremental_structural","df_enable_localized_structural","df_enable_structural_cooldown","df_enable_burial","df_enable_burial_survival","df_enable_rescue","df_enable_rescue_pathfinding","df_enable_concurrent_rescue","df_enable_persistent_rescue","df_enable_adaptive_rescue","df_enable_structural_evacuation","df_enable_structural_hauling","df_enable_structural_nutrition","df_enable_destructible_stockpiles","df_enable_dynamic_construction_staging","df_enable_resilient_logistics","df_enable_logistics_audit","df_enable_surface_navigation","df_enable_surface_gravity","df_enable_foundation_support","df_enable_support_graph","df_enable_structural_debris","df_enable_surface_debris","df_enable_debris_impact","df_enable_built_kit_provenance","df_enable_staircase_support","df_enable_unrestricted_hydrology","df_enable_flooded_debris_impact","df_enable_hydraulic_debris_burial","df_enable_extended_hydraulic_displacement","df_enable_emergency_access","df_enable_corridor_access","df_enable_general_access","df_enable_cost_aware_access","df_enable_persistent_access","df_enable_dynamic_access","df_enable_fair_access","df_enable_durable_access","df_enable_immediate_access","df_enable_managed_access","df_enable_cooled_access","df_enable_adaptive_access","df_enable_reactive_access","df_enable_precise_access","df_enable_vertical_access","df_enable_stacked_access","df_enable_mixed_level_access","df_enable_extended_approach","df_enable_complete_prefix_access","df_enable_indexed_prefix_access","df_enable_stair_reconstruction","df_enable_reconstruction_policy","df_enable_general_reconstruction"}){var m=typeof(Native).GetMethod(name);Check(m!=null&&(int)m.Invoke(null,new object[]{w})==0,name);}
   Check(Native.df_enable_structural_history(w)==0&&Native.df_enable_strict_repair_claims(w)==0&&Native.df_enable_fair_construction_scheduling(w)==0,"modes");
   ComponentSmoke.Run(Save(w));
   Check(Projects.Enable(w)==0,"enable");
   SchedulerSmoke(w);
   var t=new uint[]{2437,2433,2429,2395,2391,2387,2383,2379};var s=t.Select(x=>x+1u).ToArray();var r=Enumerable.Range(7,8).Reverse().Select(x=>(Projects.Recipe)x).ToArray();
   uint id=999;Check(Projects.Create(w,1,t,new uint[1],r,null,ref id)==-1&&id==999,"length reject");
   Check(Projects.Create(w,1,t,s,r,new uint[]{99},ref id)==-2&&id==999,"dependency reject");
   Check(Projects.Create(w,1,t,s,r,null,ref id)==0&&id==1,"create");
   Check(Projects.List(w,out var ids)==0&&ids.SequenceEqual(new uint[]{1}),"list");
   Check(Projects.Read(w,id,out var p)==0&&p.Status==Projects.State.Draft&&p.LiveMembers==0&&p.Ready&&p.NominalKits==8&&p.NominalWorkTicks==200&&p.Targets.SequenceEqual(t.Reverse())&&p.Recipes.SequenceEqual(r.Reverse()),"draft snapshot");
   Check(Projects.Cancel(w,id)==0&&Projects.Read(w,id,out p)==0&&p.Status==Projects.State.Cancelled&&p.NominalKits==8&&p.Recipes.SequenceEqual(r.Reverse()),"cancel history");
   Console.WriteLine("PASS Stage582 managed typed wrapper lengths=PASS failed_id=PASS snapshot=PASS terminal=PASS");
  }finally{Native.df_destroy(w);}
 }
}
