using System;
using System.Linq;
using FortressEngine;

static class GroupSmoke {
 static void Check(bool ok,string what) { if(!ok) throw new Exception(what); }
 static byte[] Snap(IntPtr w) {
  Check(Native.df_save_size(w,out uint n)==0,"size");
  var b=new byte[checked((int)n)];
  Check(Native.df_save(w,b,n)==0,"save");return b;
 }
 static void Main() {
  Check(Native.df_abi_version()==1 && Native.df_feature_version()==224,"version");
  var cfg=new Native.Config {width=16,height=16,levels=8,dwarves=3,seed=42};
  var w=Native.df_create(ref cfg);Check(w!=IntPtr.Zero,"create");
  try {
   foreach(var name in new string[] {"df_enable_populated_structural","df_enable_incremental_structural","df_enable_localized_structural","df_enable_structural_cooldown","df_enable_burial","df_enable_burial_survival","df_enable_rescue","df_enable_rescue_pathfinding","df_enable_concurrent_rescue","df_enable_persistent_rescue","df_enable_adaptive_rescue","df_enable_structural_evacuation","df_enable_structural_hauling","df_enable_structural_nutrition","df_enable_destructible_stockpiles","df_enable_dynamic_construction_staging","df_enable_resilient_logistics","df_enable_logistics_audit","df_enable_surface_navigation","df_enable_surface_gravity","df_enable_foundation_support","df_enable_support_graph","df_enable_structural_debris","df_enable_surface_debris","df_enable_debris_impact","df_enable_built_kit_provenance","df_enable_staircase_support","df_enable_unrestricted_hydrology","df_enable_flooded_debris_impact","df_enable_hydraulic_debris_burial","df_enable_extended_hydraulic_displacement","df_enable_emergency_access","df_enable_corridor_access","df_enable_general_access","df_enable_cost_aware_access","df_enable_persistent_access","df_enable_dynamic_access","df_enable_fair_access","df_enable_durable_access","df_enable_immediate_access","df_enable_managed_access","df_enable_cooled_access","df_enable_adaptive_access","df_enable_reactive_access","df_enable_precise_access","df_enable_vertical_access","df_enable_stacked_access","df_enable_mixed_level_access","df_enable_extended_approach","df_enable_complete_prefix_access","df_enable_indexed_prefix_access","df_enable_stair_reconstruction","df_enable_reconstruction_policy","df_enable_general_reconstruction","df_enable_structural_history"}) {
    var m=typeof(Native).GetMethod(name);Check(m!=null,name+" missing");
    Check((int)m.Invoke(null,new object[]{w})==0,name);
   }
   var sites=new[]{new Native.Point{x=5,y=5,z=4},new Native.Point{x=10,y=5,z=4}};
   foreach(var p in sites) {
    Check(Native.df_designate_structural_wall(w,p.x,p.y,p.z,4)==0,"designation");
    Check(Native.df_get_construction_provenance(w,p.x,p.y,p.z,out int r,out int u)==1&&r==7&&u==0,"pending");
   }
   var before=Snap(w);Check(Native.df_journal_begin(w)==0,"journal begin");
   Check(Native.AbandonConstructionGroup(w,new[]{sites[0],sites[0]})==-1,"duplicate");
   Check(Native.df_journal_count(w)==0&&Snap(w).SequenceEqual(before),"rollback");
   Check(Native.AbandonConstructionGroup(w,sites)==0,"group");
   foreach(var p in sites) Check(Native.df_get_construction_provenance(w,p.x,p.y,p.z,out int r,out int u)==0&&r==0&&u==0,"released");
   Check(Native.df_journal_count(w)==3&&Native.df_audit_logistics(w)==0,"audit");
   var j=new Native.Command[3];Check(Native.df_journal_copy(w,j,3)==3,"copy");
   Check(j[0].kind==208&&j[0].a==2&&j[1].kind==209&&j[1].a==1109&&j[2].kind==209&&j[2].a==1114&&j.All(c=>c.tick==0&&c.b==0&&c.c==0),"frame");
   var after=Snap(w);var q=Native.df_replay(before,(uint)before.Length,j,3,0);Check(q!=IntPtr.Zero,"replay");
   try {Check(Snap(q).SequenceEqual(after)&&Native.df_audit_logistics(q)==0,"replay bytes");} finally {Native.df_destroy(q);}
   Console.WriteLine("MANAGED_GROUP_PASS production binding, exact frame and replay");
  } finally {Native.df_destroy(w);}
 }
}
