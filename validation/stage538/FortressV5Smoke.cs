using System;
using System.Collections.Generic;
using System.Linq;
using FortressEngine;

// Runs in a standalone managed consumer and the licensed Unity player.
// The only simulation mutations are exported public C ABI commands.
public static class FortressV5Smoke {
    static void Check(bool ok,string what) { if(!ok)throw new Exception("V5: "+what); }
    static byte[] Save(IntPtr w) {
        Check(Native.df_save_size(w,out uint size)==0&&size>0,"size");
        var bytes=new byte[checked((int)size)];
        Check(Native.df_save(w,bytes,size)==0,"save");return bytes;
    }
    static bool State(IntPtr w,int x,int y,int z,int status,int uid) {
        return Native.df_get_construction_provenance(w,x,y,z,out int recipe,out int id)==status&&recipe==7&&id==uid;
    }
    static void Step(IntPtr w) { Check(Native.df_step(w,1)==0&&Native.df_audit_logistics(w)==0,"step/audit"); }
    static void Build(IntPtr w,int x,int y,int z,int uid) {
        Check(Native.df_designate_structural_wall(w,x,y,z,4)==0&&Native.df_supply_structural_item(w,4,0,0,z)==0,"build input");
        for(int i=0;i<400&&!State(w,x,y,z,2,uid);++i)Step(w);
        Check(State(w,x,y,z,2,uid),"built original UID "+uid);
    }
    public static void Run(Action<string> log) {
        var cfg=new Native.Config{width=8,height=8,levels=8,dwarves=3,seed=42};
        IntPtr w=Native.df_create(ref cfg), clone=IntPtr.Zero, replay=IntPtr.Zero;
        Check(w!=IntPtr.Zero,"create");
        try {
            Check(Native.df_abi_version()==1&&Native.df_feature_version()==223,"ABI");
            Check(Native.df_get_automatic_overload(w)==0&&Native.df_set_automatic_overload(w,1)==-2,"disabled mode");
            var initial=Save(w);Check(Native.df_journal_begin(w)==0,"journal begin");
            Check(Native.df_enable_populated_structural(w)==0,"df_enable_populated_structural");
            Check(Native.df_enable_incremental_structural(w)==0,"df_enable_incremental_structural");
            Check(Native.df_enable_localized_structural(w)==0,"df_enable_localized_structural");
            Check(Native.df_enable_structural_cooldown(w)==0,"df_enable_structural_cooldown");
            Check(Native.df_enable_burial(w)==0,"df_enable_burial");
            Check(Native.df_enable_burial_survival(w)==0,"df_enable_burial_survival");
            Check(Native.df_enable_rescue(w)==0,"df_enable_rescue");
            Check(Native.df_enable_rescue_pathfinding(w)==0,"df_enable_rescue_pathfinding");
            Check(Native.df_enable_concurrent_rescue(w)==0,"df_enable_concurrent_rescue");
            Check(Native.df_enable_persistent_rescue(w)==0,"df_enable_persistent_rescue");
            Check(Native.df_enable_adaptive_rescue(w)==0,"df_enable_adaptive_rescue");
            Check(Native.df_enable_structural_evacuation(w)==0,"df_enable_structural_evacuation");
            Check(Native.df_enable_structural_hauling(w)==0,"df_enable_structural_hauling");
            Check(Native.df_enable_structural_nutrition(w)==0,"df_enable_structural_nutrition");
            Check(Native.df_enable_destructible_stockpiles(w)==0,"df_enable_destructible_stockpiles");
            Check(Native.df_enable_dynamic_construction_staging(w)==0,"df_enable_dynamic_construction_staging");
            Check(Native.df_enable_resilient_logistics(w)==0,"df_enable_resilient_logistics");
            Check(Native.df_enable_logistics_audit(w)==0,"df_enable_logistics_audit");
            Check(Native.df_enable_surface_navigation(w)==0,"df_enable_surface_navigation");
            Check(Native.df_enable_surface_gravity(w)==0,"df_enable_surface_gravity");
            Check(Native.df_enable_foundation_support(w)==0,"df_enable_foundation_support");
            Check(Native.df_enable_support_graph(w)==0,"df_enable_support_graph");
            Check(Native.df_enable_structural_debris(w)==0,"df_enable_structural_debris");
            Check(Native.df_enable_surface_debris(w)==0,"df_enable_surface_debris");
            Check(Native.df_enable_debris_impact(w)==0,"df_enable_debris_impact");
            Check(Native.df_enable_built_kit_provenance(w)==0,"df_enable_built_kit_provenance");
            Check(Native.df_enable_staircase_support(w)==0,"df_enable_staircase_support");
            Check(Native.df_enable_unrestricted_hydrology(w)==0,"df_enable_unrestricted_hydrology");
            Check(Native.df_enable_flooded_debris_impact(w)==0,"df_enable_flooded_debris_impact");
            Check(Native.df_enable_hydraulic_debris_burial(w)==0,"df_enable_hydraulic_debris_burial");
            Check(Native.df_enable_extended_hydraulic_displacement(w)==0,"df_enable_extended_hydraulic_displacement");
            Check(Native.df_enable_emergency_access(w)==0,"df_enable_emergency_access");
            Check(Native.df_enable_corridor_access(w)==0,"df_enable_corridor_access");
            Check(Native.df_enable_general_access(w)==0,"df_enable_general_access");
            Check(Native.df_enable_cost_aware_access(w)==0,"df_enable_cost_aware_access");
            Check(Native.df_enable_persistent_access(w)==0,"df_enable_persistent_access");
            Check(Native.df_enable_dynamic_access(w)==0,"df_enable_dynamic_access");
            Check(Native.df_enable_fair_access(w)==0,"df_enable_fair_access");
            Check(Native.df_enable_durable_access(w)==0,"df_enable_durable_access");
            Check(Native.df_enable_immediate_access(w)==0,"df_enable_immediate_access");
            Check(Native.df_enable_managed_access(w)==0,"df_enable_managed_access");
            Check(Native.df_enable_cooled_access(w)==0,"df_enable_cooled_access");
            Check(Native.df_enable_adaptive_access(w)==0,"df_enable_adaptive_access");
            Check(Native.df_enable_reactive_access(w)==0,"df_enable_reactive_access");
            Check(Native.df_enable_precise_access(w)==0,"df_enable_precise_access");
            Check(Native.df_enable_vertical_access(w)==0,"df_enable_vertical_access");
            Check(Native.df_enable_stacked_access(w)==0,"df_enable_stacked_access");
            Check(Native.df_enable_mixed_level_access(w)==0,"df_enable_mixed_level_access");
            Check(Native.df_enable_extended_approach(w)==0,"df_enable_extended_approach");
            Check(Native.df_enable_complete_prefix_access(w)==0,"df_enable_complete_prefix_access");
            Check(Native.df_enable_indexed_prefix_access(w)==0,"df_enable_indexed_prefix_access");
            Check(Native.df_enable_stair_reconstruction(w)==0,"df_enable_stair_reconstruction");
            Check(Native.df_enable_reconstruction_policy(w)==0,"df_enable_reconstruction_policy");
            Check(Native.df_enable_general_reconstruction(w)==0,"df_enable_general_reconstruction");
            const int z=4,a=z*64+9,b=z*64+13;
            Build(w,1,1,z,1);Build(w,5,1,z,2);Build(w,5,5,z,3);
            // Same ordinary storage geometry as the passed Stage533 fixture.
            for(int x=0;x<7;++x)Check(Native.df_designate_structural_stockpile(w,x,7,z)==0,"storage row 7");
            for(int x=0;x<7;++x)if(x!=5)Check(Native.df_designate_structural_stockpile(w,x,6,z)==0,"storage row 6");
            for(int x=0;x<3;++x)Check(Native.df_designate_structural_stockpile(w,x,5,z)==0,"storage row 5");
            for(int i=0;i<7;++i)Check(Native.df_supply_structural_item(w,7,1,1,z+1)==0,"load A");
            for(int i=0;i<5;++i)Check(Native.df_supply_structural_item(w,7,5,1,z+1)==0,"load B");
            var before=Save(w);
            Check(Native.df_get_structural_overload(w,out int tile,out int uid,out ulong excess)==0&&tile==a&&uid==1&&excess>0,"candidate");
            Check(Native.df_apply_structural_overload(w,tile,uid+1)==-2&&Save(w).SequenceEqual(before),"wrong UID atomic");
            Check(Native.df_set_automatic_overload(w,1)==0&&Native.df_get_automatic_overload(w)==1,"automatic activation");
            int count=Native.df_journal_count(w);
            Step(w);Check(State(w,1,1,z,4,1)&&State(w,5,1,z,2,2),"first root");
            Step(w);Check(State(w,1,1,z,4,1)&&State(w,5,1,z,4,2),"second root");
            var middle=Save(w);Check(middle[4]==171,"save envelope");
            clone=Native.df_load(middle,(uint)middle.Length);
            Check(clone!=IntPtr.Zero&&Save(clone).SequenceEqual(middle),"active restore");
            for(int i=0;i<800&&!(State(w,1,1,z,2,1)&&State(w,5,1,z,2,2));++i) {
                Step(w);Step(clone);Check(Save(w).SequenceEqual(Save(clone)),"continuation");
            }
            for(int i=0;i<20;++i) {
                Check(State(w,1,1,z,2,1)&&State(w,5,1,z,2,2)&&State(w,5,5,z,2,3),"restored original kits");
                Step(w);Step(clone);Check(Save(w).SequenceEqual(Save(clone)),"stable continuation");
            }
            Check(State(w,1,1,z,2,1)&&State(w,5,1,z,2,2)&&State(w,5,5,z,2,3),"final kits");
            Check(Native.df_get_structural_overload(w,out tile,out uid,out excess)==0&&tile==-1&&uid==0&&excess==0,"stable candidate");
            Check(Native.df_get_automatic_overload(w)==1,"continuous activation");
            int n=Native.df_copy_items(w,null,0);Check(n==12,"cargo count");
            var items=new Native.Item[n];Check(Native.df_copy_items(w,items,n)==n,"cargo copy");
            var ids=new HashSet<int>();foreach(var item in items)Check(item.type==7&&item.id>=4&&item.id<=15&&ids.Add(item.id),"cargo identity");
            Check(Native.df_journal_count(w)==count,"autonomous journal count");
            var commands=new Native.Command[count];Check(Native.df_journal_copy(w,commands,count)==count,"journal copy");
            Check(commands.Count(c=>c.kind==207)==1&&!commands.Any(c=>c.kind==206),"automatic command semantics");
            Check(Native.df_get_stats(w,out Native.Stats stats)==0,"stats");
            replay=Native.df_replay(initial,(uint)initial.Length,commands,count,stats.tick);
            Check(replay!=IntPtr.Zero&&Native.df_audit_logistics(replay)==0&&Save(replay).SequenceEqual(Save(w)),"journal replay");
            log("MANAGED_V5_OVERLOAD_RECOVERY_PASS roots=2 original_kits=2 cargo=12 stable_ticks=20 envelope=171 journal=207 replay=PASS tick="+stats.tick);
        } finally {
            if(replay!=IntPtr.Zero)Native.df_destroy(replay);
            if(clone!=IntPtr.Zero)Native.df_destroy(clone);
            Native.df_destroy(w);
        }
    }
}
