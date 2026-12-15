using System;
using System.Linq;
using FortressEngine;
using Projects=FortressEngine.ConstructionProjects;
static class TypedSmoke {
 static void Check(bool ok,string what){if(!ok)throw new Exception(what);}
 static void Main(){
  Check(Projects.Supported&&Native.df_feature_version()==227,"feature");
  var cfg=new Native.Config{width=24,height=24,levels=8,dwarves=8,seed=42};
  var w=Native.df_create(ref cfg);Check(w!=IntPtr.Zero,"world");
  try{
   foreach(var name in new string[] {"df_enable_populated_structural","df_enable_incremental_structural","df_enable_localized_structural","df_enable_structural_cooldown","df_enable_burial","df_enable_burial_survival","df_enable_rescue","df_enable_rescue_pathfinding","df_enable_concurrent_rescue","df_enable_persistent_rescue","df_enable_adaptive_rescue","df_enable_structural_evacuation","df_enable_structural_hauling","df_enable_structural_nutrition","df_enable_destructible_stockpiles","df_enable_dynamic_construction_staging","df_enable_resilient_logistics","df_enable_logistics_audit","df_enable_surface_navigation","df_enable_surface_gravity","df_enable_foundation_support","df_enable_support_graph","df_enable_structural_debris","df_enable_surface_debris","df_enable_debris_impact","df_enable_built_kit_provenance","df_enable_staircase_support","df_enable_unrestricted_hydrology","df_enable_flooded_debris_impact","df_enable_hydraulic_debris_burial","df_enable_extended_hydraulic_displacement","df_enable_emergency_access","df_enable_corridor_access","df_enable_general_access","df_enable_cost_aware_access","df_enable_persistent_access","df_enable_dynamic_access","df_enable_fair_access","df_enable_durable_access","df_enable_immediate_access","df_enable_managed_access","df_enable_cooled_access","df_enable_adaptive_access","df_enable_reactive_access","df_enable_precise_access","df_enable_vertical_access","df_enable_stacked_access","df_enable_mixed_level_access","df_enable_extended_approach","df_enable_complete_prefix_access","df_enable_indexed_prefix_access","df_enable_stair_reconstruction","df_enable_reconstruction_policy","df_enable_general_reconstruction"}){var m=typeof(Native).GetMethod(name);Check(m!=null&&(int)m.Invoke(null,new object[]{w})==0,name);}
   Check(Native.df_enable_structural_history(w)==0&&Native.df_enable_strict_repair_claims(w)==0&&Native.df_enable_fair_construction_scheduling(w)==0,"modes");
   Check(Projects.Enable(w)==0,"enable");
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
