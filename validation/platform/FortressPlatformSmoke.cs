// Staged into a disposable Unity project by Qualify-WindowsUnity.ps1.
using System;
using System.Collections;
using System.Collections.Generic;
using System.Diagnostics;
using System.IO;
using System.Linq;
using System.Runtime.InteropServices;
using FortressEngine;
using UnityEngine;
using Debug = UnityEngine.Debug;

public sealed class FortressPlatformSmoke : MonoBehaviour {
    // PROCESS_MEMORY_COUNTERS_EX: two DWORDs followed by nine SIZE_Ts.
    // Query Win32 directly; Mono Process.PrivateMemorySize64 returned zero on 6000.6.10f1.
    [StructLayout(LayoutKind.Sequential)]
    struct WindowsMemoryCounters {
        public uint cb, pageFaultCount;
        public UIntPtr peakWorkingSetSize, workingSetSize, quotaPeakPagedPoolUsage,
            quotaPagedPoolUsage, quotaPeakNonPagedPoolUsage, quotaNonPagedPoolUsage,
            pagefileUsage, peakPagefileUsage, privateUsage;
    }
    [DllImport("kernel32.dll", ExactSpelling=true)]
    static extern IntPtr GetCurrentProcess();
    [DllImport("kernel32.dll", ExactSpelling=true, SetLastError=true)]
    [return: MarshalAs(UnmanagedType.Bool)]
    static extern bool K32GetProcessMemoryInfo(IntPtr process, ref WindowsMemoryCounters counters, uint size);
    static ulong MemorySample(int cycle) {
        GC.Collect(); GC.WaitForPendingFinalizers(); GC.Collect();
        int size=Marshal.SizeOf(typeof(WindowsMemoryCounters));
        Check(IntPtr.Size==8 && size==80 && Marshal.OffsetOf(typeof(WindowsMemoryCounters),"privateUsage").ToInt32()==72,"Windows memory counter layout");
        var counters=new WindowsMemoryCounters{cb=(uint)size};
        if(!K32GetProcessMemoryInfo(GetCurrentProcess(),ref counters,(uint)size))
            throw new Exception("K32GetProcessMemoryInfo failed, Win32 error="+Marshal.GetLastWin32Error());
        ulong bytes=counters.privateUsage.ToUInt64(), resident=counters.workingSetSize.ToUInt64();
        Check(bytes>0 && resident>0,"nonzero Windows private and resident bytes required");
        Debug.Log("WINDOWS_MEMORY_SAMPLE cycle="+cycle+" privateBytes="+bytes+" workingSetBytes="+resident);
        return bytes;
    }
    static void Check(bool ok, string what) { if (!ok) throw new Exception(what); }
    static string Arg(string key) {
        var args = Environment.GetCommandLineArgs();
        int i = Array.IndexOf(args, key); if (i < 0 || i + 1 >= args.Length) throw new Exception("Missing " + key); return args[i+1];
    }
    static byte[] Save(IntPtr w) {
        Check(w != IntPtr.Zero, "native save handle");
        Check(Native.df_save_size(w, out uint size) == 0 && size > 0, "native save size");
        var bytes = new byte[checked((int)size)]; Check(Native.df_save(w, bytes, size) == 0, "native save"); return bytes;
    }
    static void Equal(byte[] a, byte[] b, string what) { Check(a.SequenceEqual(b), what); }
    static Native.Command[] Journal(string file, out uint tick) {
        using (var stream = File.OpenRead(file)) using (var r = new BinaryReader(stream)) {
            tick = r.ReadUInt32(); uint n = r.ReadUInt32(); Check(n <= 1000000 && stream.Length == 8L + 20L*n, "journal length");
            var commands = new Native.Command[checked((int)n)];
            for (int i=0; i<commands.Length; ++i) commands[i]=new Native.Command {tick=r.ReadUInt32(),kind=r.ReadInt32(),a=r.ReadInt32(),b=r.ReadInt32(),c=r.ReadInt32()};
            return commands;
        }
    }
    static byte[] Replay(byte[] initial, Native.Command[] commands, uint tick, bool audit) {
        IntPtr world = Native.df_replay(initial, (uint)initial.Length, commands, commands.Length, tick);
        Check(world != IntPtr.Zero, "native replay rejected");
        try { if (audit) Check(Native.df_audit_logistics(world) == 0, "native replay audit"); return Save(world); }
        finally { Native.df_destroy(world); }
    }
    static void VerifyFixtures(string root) {
        // All 433 retained triples are exercised via managed P/Invoke, not a subprocess.
        string[] paths = Directory.GetFiles(root, "*.initial", SearchOption.AllDirectories);
        Array.Sort(paths, StringComparer.Ordinal); Check(paths.Length == 433, "fixture count");
        foreach (string p in paths) {
            byte[] initial = File.ReadAllBytes(p), expected = File.ReadAllBytes(Path.ChangeExtension(p,".expected"));
            Native.Command[] commands = Journal(Path.ChangeExtension(p,".journal"), out uint tick);
            Equal(Replay(initial,commands,tick,true),expected,"fixture replay: "+p);
            IntPtr world = Native.df_load(expected,(uint)expected.Length); Check(world != IntPtr.Zero,"fixture restore: "+p);
            try { Equal(Save(world),expected,"fixture canonical: "+p); Check(Native.df_audit_logistics(world)==0,"fixture audit: "+p); }
            finally { Native.df_destroy(world); }
            Debug.Log("MANAGED_FIXTURE_PASS " + p);
        }
        Debug.Log("MANAGED_RETAINED_REPLAY_PASS 433/433");
    }
    static void GuardedSnapshot(FortressSimulation sim, string root) {
        string path = Path.Combine(root,"stage363-fixtures","operational_haul_protection.initial");
        var commands = Journal(Path.ChangeExtension(path,".journal"),out uint tick);
        Check(commands.Length > 0 && commands[commands.Length-1].kind == 128 && commands[commands.Length-1].tick == tick,"guard fixture boundary");
        var prefix = new Native.Command[commands.Length-1]; Array.Copy(commands,prefix,prefix.Length);
        byte[] before = Replay(File.ReadAllBytes(path),prefix,tick,true);
        Check(sim.LoadState(before),"component load guard boundary");
        var target=commands[commands.Length-1].a;
        int x=target%sim.Width, y=(target/sim.Width)%sim.Height,z=target/(sim.Width*sim.Height);
        sim.SetLayer(z);
        Check(sim.GetConstructionProvenance(x,y,z,out int recipe,out int uid)==2 && uid==1,"guard target provenance");
        int changes=0; Action changed=()=>++changes; sim.SnapshotChanged+=changed;
        try {
            Check(sim.OperationalGuardedDeconstruction(x,y,z)==0,"guarded demolition");
            Check(changes==1,"successful guard must publish exactly one snapshot while paused");
            Equal(sim.SaveState(),File.ReadAllBytes(Path.ChangeExtension(path,".expected")),"guarded component final state");
            byte[] valid=sim.SaveState(); int prior=changes;
            Check(sim.OperationalGuardedDeconstruction(x,y,z)<0 && changes==prior,"rejected guard must not publish a snapshot");
            Equal(sim.SaveState(),valid,"guarded rejection mutated state");
        } finally {sim.SnapshotChanged-=changed;}
        Debug.Log("MANAGED_GUARD_SNAPSHOT_PASS");
    }
    static void LatestRecords(FortressSimulation sim,string root) {
        string p=Path.Combine(root,"stage368-fixtures","hazard_route_midpoint.expected");
        byte[] cp=File.ReadAllBytes(p); Check(sim.LoadState(cp),"route checkpoint load");
        int count=0; foreach(var d in sim.Dwarves) {int n=sim.CopyEvacuationRoute((uint)d.id,out Native.Point[] points); Check(n>=0 && n==points.Length,"route buffer"); if(n>0)count+=n;}
        Check(count>0,"nonempty persisted route required"); Equal(sim.SaveState(),cp,"route read-only");
        p=Path.Combine(root,"stage370-fixtures","closure_full_queue.expected"); cp=File.ReadAllBytes(p); Check(sim.LoadState(cp),"closure checkpoint load");
        Check(sim.CopyDemolitionJobs(out var jobs)==0 && jobs.Length==0,"queue empty at completion");
        int nHistory=sim.CopyStructuralHistory(out var events,out uint omitted); Check(nHistory>0 && events.Length==nHistory,"history array");
        var first=events[0]; int siteCount=sim.CopyStructuralSiteHistory(first.x,first.y,first.z,out var site,out uint omittedSite);
        Check(siteCount>0 && site.Length==siteCount && omittedSite==omitted,"site history");
        var pages=new List<Native.StructuralHistoryEvent>(); uint cursor=0;
        for(int i=0;i<=nHistory;++i){int n=sim.PageStructuralSiteHistory(first.x,first.y,first.z,cursor,1,out var page,out uint next,out uint o); Check(n>=0 && n==page.Length && o==omitted,"history page"); pages.AddRange(page);if(n==0)break;Check(next>cursor,"history cursor");cursor=next;}
        Check(pages.SequenceEqual(site),"paginated history equivalence"); Equal(sim.SaveState(),cp,"history reads changed checkpoint");
        Debug.Log("MANAGED_ROUTE_HISTORY_PASS");
    }
    static void StructuralThermal(FortressSimulation sim,string root) {
        var cp=File.ReadAllBytes(Path.Combine(root,"stage374-fixtures","coupled_activation.initial"));
        Check(sim.LoadState(cp)&&sim.EnableStructuralThermal()==0,"coupled activation");
        Check(sim.AddHeat(3,2,4)==0&&sim.TryGetThermalTile(3,2,4,out var hot)&&hot.temperature>=335,"coupled heat");
        var start=new Native.Point{x=1,y=2,z=4};var goal=new Native.Point{x=5,y=2,z=4};
        Check(sim.PlanRoute(start,goal,1000,out var route,out var rs)==7,"coupled detour");
        var saved=sim.SaveState();Check(sim.LoadState(saved),"coupled load");Equal(sim.SaveState(),saved,"coupled canonical");
        Check(sim.EnablePhases()==-2,"coupled phase restriction");Equal(sim.SaveState(),saved,"phase rejection mutated state");
        Check(sim.RemoveHeat(3,2,4)==0&&sim.PlanRoute(start,goal,1000,out route,out rs)==5,"coupled cooling route");
        Debug.Log("MANAGED_STRUCTURAL_THERMAL_PASS");
        Check(sim.EnableStructuralPhases()==0,"phase coupling activation");
        Check(sim.TryGetThermalTile(12,12,4,out var before)&&sim.AddWater(12,12,4)==0,"phase water addition");
        Check(sim.TryGetPhaseTile(12,12,4,out var phase)&&phase.water==1&&phase.magma==0&&phase.steam==0,"phase query");
        Check(sim.TryGetThermalTile(12,12,4,out var after)&&after.energy==before.energy+293,"water enthalpy");
        var phaseSave=sim.SaveState();Check(sim.LoadState(phaseSave),"phase load");Equal(sim.SaveState(),phaseSave,"phase canonical");
        Debug.Log("MANAGED_STRUCTURAL_PHASES_PASS");
        Check(sim.EnableStructuralMagma()==0,"magma coupling activation");
        Check(sim.TryGetThermalTile(12,12,4,out var meltBefore)&&sim.AddMagma(12,12,4)==0,"coupled magma addition");
        Check(sim.TryGetPhaseTile(12,12,4,out var melt)&&melt.water==1&&melt.magma==1&&melt.latent==400,"coupled magma phase query");
        Check(sim.TryGetThermalTile(12,12,4,out var meltAfter)&&meltAfter.energy==meltBefore.energy+1800,"magma enthalpy");
        var meltSave=sim.SaveState();Check(sim.LoadState(meltSave),"magma load");Equal(sim.SaveState(),meltSave,"magma canonical");
        Check(sim.DrainMagma(12,12,4)==0,"coupled magma drain");
        Debug.Log("MANAGED_STRUCTURAL_MAGMA_PASS");
        Check(sim.EnableStructuralStrength()==0,"strength coupling activation");
        Check(sim.GetStructuralStrengthStats(out ulong failures,out ulong buriedHeatLost,out ulong weakenedKits)==0&&failures==0&&buriedHeatLost==0&&weakenedKits==0,"initial strength stats");
        var strengthSave=sim.SaveState();Check(sim.LoadState(strengthSave),"strength load");Equal(sim.SaveState(),strengthSave,"strength canonical");
        var failed=File.ReadAllBytes(Path.Combine(root,"stage377-fixtures","strength_foundation.expected"));
        Check(sim.LoadState(failed)&&sim.GetStructuralStrengthStats(out failures,out buriedHeatLost,out weakenedKits)==0&&failures==1,"strength failure telemetry");Equal(sim.SaveState(),failed,"strength failure canonical");
        var fatal=File.ReadAllBytes(Path.Combine(root,"stage377-fixtures","strength_fatal_burial.expected"));
        Check(sim.LoadState(fatal)&&sim.GetStructuralStrengthStats(out failures,out buriedHeatLost,out weakenedKits)==0&&buriedHeatLost==1286,"buried thermal telemetry");Equal(sim.SaveState(),fatal,"fatal burial canonical");
        Debug.Log("MANAGED_STRUCTURAL_STRENGTH_PASS");
        var itemStart=File.ReadAllBytes(Path.Combine(root,"stage378-fixtures","item_heat_activation.initial"));
        Check(sim.LoadState(itemStart)&&sim.EnableItemEnthalpy()==0,"item enthalpy activation");
        Check(sim.GetItemEnthalpy(1,out uint itemHeat)==0&&itemHeat==293,"item enthalpy query");
        Check(sim.GetItemEnergyStats(out ulong itemEnergy,out ulong itemAdded,out ulong itemRemoved)==0&&itemEnergy==586&&itemAdded==586&&itemRemoved==0,"item energy ledger");
        var itemSave=sim.SaveState();Check(sim.LoadState(itemSave),"item load");Equal(sim.SaveState(),itemSave,"item canonical");
        var product=File.ReadAllBytes(Path.Combine(root,"stage378-fixtures","item_hot_smelting.expected"));
        Check(sim.LoadState(product)&&sim.GetItemEnthalpy(1,out itemHeat)==-2&&sim.GetItemEnthalpy(3,out itemHeat)==0&&itemHeat>0,"consumed and product enthalpy");Equal(sim.SaveState(),product,"product canonical");
        Debug.Log("MANAGED_ITEM_ENTHALPY_PASS");
        Check(sim.EnableBasaltRecovery()==0,"basalt recovery activation");
        Check(sim.GetBasaltRecoveryStats(out ulong harvested,out ulong active)==0&&harvested==0&&active==0,"initial basalt ledger");
        var basaltSave=sim.SaveState();Check(sim.LoadState(basaltSave),"basalt mode load");Equal(sim.SaveState(),basaltSave,"basalt mode canonical");
        var aggregate=File.ReadAllBytes(Path.Combine(root,"stage379-fixtures","basalt_fragment_aggregation.expected"));
        Check(sim.LoadState(aggregate)&&sim.GetBasaltUnits(1,out uint units)==0&&units==7,"basalt quantity");
        Check(sim.GetBasaltRecoveryStats(out harvested,out active)==0&&harvested==7&&active==7,"basalt quantity ledger");Equal(sim.SaveState(),aggregate,"basalt aggregate canonical");
        Debug.Log("MANAGED_BASALT_RECOVERY_PASS");
        var provenanceStart=File.ReadAllBytes(Path.Combine(root,"stage382-fixtures","basalt_provenance_activation.initial"));
        Check(sim.LoadState(provenanceStart)&&sim.EnableBasaltProvenance()==0,"basalt provenance activation");
        Check(sim.CopyBasaltTransfers(null,out ulong transfers)==0&&transfers==0,"initial provenance ledger");
        var provenance=File.ReadAllBytes(Path.Combine(root,"stage382-fixtures","basalt_provenance_overflow.expected"));
        Check(sim.LoadState(provenance)&&sim.CopyBasaltTransfers(null,out transfers)==1&&transfers==1,"provenance count");
        var words=new uint[8];Check(sim.CopyBasaltTransfers(words,out transfers)==1&&words[1]==2&&words[2]==1&&words[4]==4&&words[6]==5&&words[7]==3,"transfer identity and mass");
        Equal(sim.SaveState(),provenance,"provenance canonical");Debug.Log("MANAGED_BASALT_PROVENANCE_PASS");
        var fairnessStart=File.ReadAllBytes(Path.Combine(root,"stage386","fixtures","closure_fair_activation.initial"));
        Check(sim.LoadState(fairnessStart)&&sim.EnableFairThermalEgress()==0,"fair thermal egress activation");
        var fairnessExpected=File.ReadAllBytes(Path.Combine(root,"stage386","fixtures","closure_fair_activation.expected"));
        Equal(sim.SaveState(),fairnessExpected,"fair thermal egress canonical");Debug.Log("MANAGED_FAIR_THERMAL_EGRESS_PASS");
        Check(sim.EnableSharedThermalEgress()==0,"shared thermal egress activation");
        var shared=sim.SaveState();Check(shared[4]==122&&sim.LoadState(shared),"shared egress checkpoint");Equal(sim.SaveState(),shared,"shared egress canonical");Debug.Log("MANAGED_SHARED_THERMAL_EGRESS_PASS");
        Check(sim.EnableResumableThermalEgress()==0,"resumable thermal egress activation");
        var resumable=sim.SaveState();Check(resumable[4]==123&&sim.LoadState(resumable),"resumable egress checkpoint");Equal(sim.SaveState(),resumable,"resumable egress canonical");Debug.Log("MANAGED_RESUMABLE_THERMAL_EGRESS_PASS");
    }
    IEnumerator Start() {
        // An actual player scene uses the shipping MonoBehaviour Start/Update/OnDestroy lifecycle.
        string evidence=null; FortressSimulation sim=null;
        try {
            evidence=Arg("-feEvidence"); Check(Application.platform==RuntimePlatform.WindowsPlayer && !Application.isEditor,"Windows standalone player required");
            Check(IntPtr.Size==8 && Native.df_abi_version()==1 && Native.df_feature_version()>=225,"platform/ABI feature");
            FortressPlatformLayouts.Verify(); Debug.Log("MANAGED_LAYOUT_PASS 39 structures 274 fields");
            sim=new GameObject("Qualification simulation").AddComponent<FortressSimulation>();
        } catch(Exception e) { Fail(e); yield break; }
        float deadline=Time.realtimeSinceStartup+45f;
        while(sim.Stats.tick<20 && Time.realtimeSinceStartup<deadline) yield return null;
        try {
            Check(sim.Stats.tick>=20 && sim.Layer.Length==sim.Width*sim.Height && sim.Dwarves.Length==10,"runtime Start/Update/arrays");
            sim.SetPaused(true); byte[] saved=sim.SaveState(); int generation=sim.WorldGeneration;
            Check(sim.LoadState(saved)&&sim.WorldGeneration==generation+1,"component load"); Equal(sim.SaveState(),saved,"component canonical");
            var corrupt=(byte[])saved.Clone();corrupt[0]^=1; generation=sim.WorldGeneration;
            Check(!sim.LoadState(corrupt)&&sim.WorldGeneration==generation,"invalid component load"); Equal(sim.SaveState(),saved,"invalid load changed component");
            Check(sim.CopyChunk(0,0,0,new Native.Tile[4096])==4096,"component chunk");
            Check(sim.CopyRevisions(new ulong[((sim.Width+15)/16)*((sim.Height+15)/16)*((sim.Levels+15)/16)])>0,"component revisions");
            var d=sim.Dwarves[0];var point=new Native.Point{x=d.x,y=d.y,z=d.z};
            Check(sim.PlanRoute(point,point,512,out var path,out var routeStats)==1 && path.Length==1 && path[0].Equals(point) && routeStats.required==1,"by-value point and route marshaling");
            Check(Marshal.PtrToStringAnsi(Native.df_material_name(4))=="Masonry kit","borrowed native name marshaling");
            Debug.Log("UNITY_LIFECYCLE_PASS at tick "+sim.Stats.tick);
            // Actual real-time loop stopped; deterministic sustained runs use native ticks rather than frame timing.
            var initial=sim.BeginReplay(); bool command=false;
            for(int y=0;y<sim.Height&&!command;++y)for(int x=0;x<sim.Width&&!command;++x) if(sim.Layer[y*sim.Width+x].material!=0)command=sim.Mine(x,y,sim.ViewLevel)==0;
            if(!command){sim.SetLayer(0);for(int y=0;y<sim.Height&&!command;++y)for(int x=0;x<sim.Width&&!command;++x) if(sim.Layer[y*sim.Width+x].material!=0)command=sim.Mine(x,y,0)==0;}
            Check(command,"component accepted mine command"); var journal=sim.CopyJournal();Check(journal.Length>0,"component journal");
            Equal(Replay(initial,journal,sim.Stats.tick,false),sim.SaveState(),"component command replay");
            string root=Arg("-feFixtureRoot"); GuardedSnapshot(sim,root); LatestRecords(sim,root); StructuralThermal(sim,root);
            VerifyFixtures(root);
            var watch=Stopwatch.StartNew();
            ulong memoryBefore=0, peakMemory=0;
            byte[] stable=initial;
            for(int i=0;i<100;++i){IntPtr a=Native.df_load(stable,(uint)stable.Length), b=Native.df_load(stable,(uint)stable.Length);try{
                Check(a!=IntPtr.Zero&&b!=IntPtr.Zero,"sustained load");Check(Native.df_step(a,100)==0,"sustained bulk");for(int t=0;t<100;++t)Check(Native.df_step(b,1)==0,"sustained single");byte[] result=Save(a);Equal(result,Save(b),"sustained deterministic");Check(sim.LoadState(result),"sustained component load");Equal(sim.SaveState(),result,"sustained component restore");
             }finally{if(a!=IntPtr.Zero)Native.df_destroy(a);if(b!=IntPtr.Zero)Native.df_destroy(b);}
                if((i+1)%10==0){ulong sample=MemorySample(i+1);if(i==9)memoryBefore=sample;peakMemory=Math.Max(peakMemory,sample);}
            }
            IntPtr continuous=Native.df_load(stable,(uint)stable.Length), branch=IntPtr.Zero;
            try {
                Check(continuous!=IntPtr.Zero,"continuous handle"); Check(Native.df_get_stats(continuous,out var startStats)==0,"continuous initial tick"); Check(Native.df_step(continuous,5000)==0,"continuous first half");
                var midpoint=Save(continuous);branch=Native.df_load(midpoint,(uint)midpoint.Length);Check(branch!=IntPtr.Zero,"continuous midpoint load");
                Check(Native.df_step(continuous,5000)==0,"continuous second half");for(int i=0;i<5;++i)Check(Native.df_step(branch,1000)==0,"continuous restored step");
                var end=Save(continuous);Equal(end,Save(branch),"continuous restored continuation");
                Check(Native.df_get_stats(continuous,out var completed)==0 && completed.tick==startStats.tick+10000,"continuous tick count");
                Check(sim.LoadState(end),"continuous component load");Equal(sim.SaveState(),end,"continuous component canonical");
            } finally {if(continuous!=IntPtr.Zero)Native.df_destroy(continuous);if(branch!=IntPtr.Zero)Native.df_destroy(branch);}
            Debug.Log("MANAGED_CONTINUOUS_PASS 10000 additional ticks");
            ulong memoryAfter=MemorySample(101);peakMemory=Math.Max(peakMemory,memoryAfter);
            // Conservative smoke ceiling, not a proof of leak freedom. The first ten
            // cycles warm the allocator; samples after GC still include native/Unity caches.
            const ulong smokeGrowthLimit=64UL*1024*1024;
            ulong growth=peakMemory-memoryBefore;
            Check(growth<=smokeGrowthLimit,"Windows private-memory smoke growth exceeded 64 MiB");
            Debug.Log("WINDOWS_MEMORY_SMOKE_PASS samples=11 baselinePrivateBytes="+memoryBefore+" peakPrivateBytes="+peakMemory+" finalPrivateBytes="+memoryAfter+" growthBytes="+growth+" limitBytes="+smokeGrowthLimit);
            Debug.Log("MANAGED_SUSTAINED_PASS 20000 ticks; seconds="+watch.Elapsed.TotalSeconds+" privateBytesBefore="+memoryBefore+" privateBytesAfter="+memoryAfter);
            Destroy(sim.gameObject);
        } catch(Exception e) { Fail(e); yield break; }
        yield return null; // allow actual Unity OnDestroy to release the component's native handle
        try { File.WriteAllText(evidence,"UNITY_WINDOWS_PLAYER_PASS\nfeature="+Native.df_feature_version()+"\nabi="+Native.df_abi_version()+"\nlayouts=39\nfields=274\nfixtures=433\npaired_ticks=20000\ncontinuous_ticks=10000\nmemory_smoke=PASS\nmemory_samples=11\ncoupled_heat=PASS\ncoupled_phases=PASS\ncoupled_magma=PASS\ncoupled_strength=PASS\nitem_enthalpy=PASS\nbasalt_recovery=PASS\nbasalt_provenance=PASS\nfair_thermal_egress=PASS\nshared_thermal_egress=PASS\n"); Debug.Log("UNITY_WINDOWS_PLAYER_PASS"); Application.Quit(0); }
        catch(Exception e) { Fail(e); }
    }
    static void Fail(Exception e){Debug.LogException(e);Application.Quit(1);}
}
