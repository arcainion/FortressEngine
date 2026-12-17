using System;
namespace FortressEngine {
 // Non-owning, simulation-thread-only facade. Caller owns the live DFWorld;
 // do not use concurrently with step/load/destroy. Negative return codes are
 // native errors; validation rejects before any native write.
 public static class ConstructionProjects {
  public enum Recipe : uint { Wall=7, UpStair=8, DownStair=9, BothStairs=10, Floor=11, Platform=12, Bridge=13, Column=14 }
  public enum State : uint { Draft=0, Active=1, Completed=2, Cancelled=3 }
  public sealed class Snapshot {
   public uint Id {get;internal set;}
   public uint Priority {get;internal set;}
   public State Status {get;internal set;}
   public uint LiveMembers {get;internal set;}
   public bool Ready {get;internal set;}
   public uint NominalKits {get;internal set;}
   public uint NominalWorkTicks {get;internal set;}
   public uint[] Targets {get;internal set;}
   public Recipe[] Recipes {get;internal set;}
   public uint[] Dependencies {get;internal set;}
  }
  public static bool Supported => Native.df_abi_version()==1 && Native.df_feature_version()>=227;
  public static int Enable(IntPtr world) => world==IntPtr.Zero?-1:!Supported?-2:Native.df_enable_construction_projects(world);
  public static int Create(IntPtr world,uint priority,uint[] targets,uint[] stages,Recipe[] recipes,uint[] dependencies,ref uint id) {
   if(world==IntPtr.Zero||priority>255||targets==null||stages==null||recipes==null||targets.Length<1||targets.Length>32||stages.Length!=targets.Length||recipes.Length!=targets.Length||(dependencies!=null&&dependencies.Length>64))return -1;
   var kinds=new uint[recipes.Length];
   for(int i=0;i<kinds.Length;++i){kinds[i]=(uint)recipes[i];if(kinds[i]<7||kinds[i]>14)return -1;}
   if(!Supported)return -2;
   int rc=Native.df_designate_typed_construction_blueprint(world,priority,targets,stages,kinds,targets.Length,dependencies,dependencies==null?0:dependencies.Length,out uint created);
   if(rc==0)id=created;return rc;
  }
  public static int Activate(IntPtr world,uint id)=>world==IntPtr.Zero||id==0?-1:!Supported?-2:Native.df_activate_construction_project(world,id);
  public static int Complete(IntPtr world,uint id)=>world==IntPtr.Zero||id==0?-1:!Supported?-2:Native.df_complete_construction_project(world,id);
  public static int Cancel(IntPtr world,uint id)=>world==IntPtr.Zero||id==0?-1:!Supported?-2:Native.df_cancel_construction_project(world,id);
  public static int List(IntPtr world,out uint[] ids) {
   ids=null;if(world==IntPtr.Zero)return -1;if(!Supported)return -2;
   int n=Native.df_copy_construction_projects(world,null,0);if(n<0)return n;if(n>256)return -3;
   var result=new uint[n];if(n>0&&Native.df_copy_construction_projects(world,result,n)!=n)return -3;
   ids=result;return 0;
  }
  public static int Read(IntPtr world,uint id,out Snapshot snapshot) {
   snapshot=null;if(world==IntPtr.Zero||id==0)return -1;if(!Supported)return -2;
   var info=new uint[7];int rc=Native.df_copy_construction_project_info(world,id,info,7);
   if(rc<0)return rc;if(rc!=7||info[0]!=id||info[1]>255||info[2]>3||info[3]<1||info[3]>32||info[4]>info[3]||info[5]>64||info[6]>1)return -3;
   int n=(int)info[3],d=(int)info[5];var targets=new uint[n];var kinds=new uint[n];var deps=new uint[d];var estimate=new uint[2];
   if(Native.df_copy_construction_project_members(world,id,0,targets,n)!=n||Native.df_copy_construction_project_recipes(world,id,kinds,n)!=n||(d>0&&Native.df_copy_construction_project_members(world,id,1,deps,d)!=d)||Native.df_copy_construction_project_estimate(world,id,estimate,2)!=2)return -3;
   var recipes=new Recipe[n];for(int i=0;i<n;++i){if(kinds[i]<7||kinds[i]>14)return -3;recipes[i]=(Recipe)kinds[i];}
   snapshot=new Snapshot{Id=id,Priority=info[1],Status=(State)info[2],LiveMembers=info[4],Ready=info[6]!=0,NominalKits=estimate[0],NominalWorkTicks=estimate[1],Targets=targets,Recipes=recipes,Dependencies=deps};return 0;
  }
 }
 // Non-owning simulation-thread facade. Individual mutations are atomic;
 // configuring cadence and lifecycle are intentionally separate commands.
 public static class AutomaticConstructionScheduler {
  public const uint MaxPeriod=1024, MaxCredit=134217728;
  public enum RequestState:uint {Queued=0,Leased=1,Completed=2,Cancelled=3}
  public sealed class Policy {
   public bool SharedEnabled {get;internal set;}
   public uint Epoch {get;internal set;}
   public uint Period {get;internal set;}
   public uint Initial {get;internal set;}
   public uint Ceiling {get;internal set;}
   public uint Credit {get;internal set;}
   public bool Lifecycle {get;internal set;}
   public uint Tick {get;internal set;}
  }
  public sealed class Request {
   public uint Id {get;internal set;}
   public uint Project {get;internal set;}
   public uint Target {get;internal set;}
   public uint Stage {get;internal set;}
   public ConstructionProjects.Recipe Recipe {get;internal set;}
   public uint Priority {get;internal set;}
   public RequestState State {get;internal set;}
  }
  public static bool Supported => Native.df_abi_version()==1 && Native.df_feature_version()>=228;
  public static int Enable(IntPtr world)=>world==IntPtr.Zero?-1:!Supported?-2:Native.df_enable_shared_staging(world);
  public static int Configure(IntPtr world,uint period,uint initial,uint ceiling){
   if(world==IntPtr.Zero||period>MaxPeriod||(period==0?(initial!=0||ceiling!=0):(initial==0||initial>ceiling||ceiling>MaxCredit)))return -1;
   return !Supported?-2:Native.df_configure_automatic_shared_scheduler(world,period,initial,ceiling);
  }
  public static int SetLifecycle(IntPtr world,bool enabled)=>world==IntPtr.Zero?-1:!Supported?-2:Native.df_configure_automatic_shared_lifecycle(world,enabled?1u:0u);
  public static int Enqueue(IntPtr world,uint priority,uint[] targets,uint[] stages,ConstructionProjects.Recipe[] recipes,uint[] dependencies,ref uint id){
   if(world==IntPtr.Zero||priority>255||targets==null||stages==null||recipes==null||targets.Length<1||targets.Length>32||stages.Length!=targets.Length||recipes.Length!=targets.Length||(dependencies!=null&&dependencies.Length>64))return -1;
   var kinds=new uint[recipes.Length];
   for(int i=0;i<kinds.Length;++i){kinds[i]=(uint)recipes[i];if(kinds[i]<7||kinds[i]>14)return -1;}
   if(!Supported)return -2;
   int rc=Native.df_enqueue_shared_group(world,priority,targets,stages,kinds,targets.Length,dependencies,dependencies==null?0:dependencies.Length,out uint created);
   if(rc==0)id=created;return rc;
  }
  public static int Cancel(IntPtr world,uint id)=>world==IntPtr.Zero||id==0?-1:!Supported?-2:Native.df_cancel_shared_group(world,id);
  public static int Migrate(IntPtr world,uint request,uint replacement)=>world==IntPtr.Zero||request==0?-1:!Supported?-2:Native.df_migrate_completed_shared_staging(world,request,replacement);
  public static int ReadPolicy(IntPtr world,out Policy policy){
   policy=null;if(world==IntPtr.Zero)return -1;if(!Supported)return -2;
   var v=new uint[8];int rc=Native.df_copy_automatic_shared_policy(world,v,v.Length);if(rc<0)return rc;
   if(rc!=8||v[0]>1||v[6]>1||v[1]>v[7]||v[2]>MaxPeriod||v[4]>MaxCredit)return -3;
   if(v[2]==0){if(v[1]!=0||v[3]!=0||v[4]!=0||v[5]!=0||v[6]!=0)return -3;}
   else {if(v[0]==0||v[3]==0||v[3]>v[4]||v[5]<v[3]||v[5]>v[4])return -3;uint credit=v[3];while(credit<v[5])credit=Math.Min(v[4],credit*2);if(credit!=v[5])return -3;}
   policy=new Policy{SharedEnabled=v[0]!=0,Epoch=v[1],Period=v[2],Initial=v[3],Ceiling=v[4],Credit=v[5],Lifecycle=v[6]!=0,Tick=v[7]};return 0;
  }
  public static int ListRequests(IntPtr world,uint project,out uint[] ids){
   ids=null;if(world==IntPtr.Zero)return -1;if(!Supported)return -2;
   int n=Native.df_copy_shared_requests(world,project,null,0);if(n<0)return n;if(n>4096)return -3;
   var v=new uint[n];if(n>0&&Native.df_copy_shared_requests(world,project,v,n)!=n)return -3;
   for(int i=0;i<n;++i)if(v[i]==0||(i>0&&v[i-1]>=v[i]))return -3;
   ids=v;return 0;
  }
  public static int ReadRequest(IntPtr world,uint id,out Request request){
   request=null;if(world==IntPtr.Zero||id==0)return -1;if(!Supported)return -2;
   var v=new uint[7];int rc=Native.df_copy_shared_request_info(world,id,v,v.Length);if(rc<0)return rc;
   if(rc!=7||v[0]!=id||v[1]==0||v[2]==v[3]||v[4]<7||v[4]>14||v[5]>255||v[6]>3)return -3;
   request=new Request{Id=v[0],Project=v[1],Target=v[2],Stage=v[3],Recipe=(ConstructionProjects.Recipe)v[4],Priority=v[5],State=(RequestState)v[6]};return 0;
  }
 }
}
