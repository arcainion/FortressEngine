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
}
