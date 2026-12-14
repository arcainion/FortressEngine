// Compiled only in the disposable licensed Windows player.
using System;
using System.IO;
using System.Linq;
using FortressEngine;
public static class Fortress2hSmoke {
 static void Check(bool ok,string what){if(!ok)throw new Exception("2h: "+what);}
 static byte[] Save(IntPtr w){
  Check(w!=IntPtr.Zero,"save handle");Check(Native.df_save_size(w,out uint size)==0&&size>0,"save size");
  var bytes=new byte[checked((int)size)];Check(Native.df_save(w,bytes,size)==0,"save");return bytes;
 }
 static void Same(IntPtr w,byte[] expected,string what){Check(Save(w).SequenceEqual(expected)&&Native.df_audit_logistics(w)==0,what);}
 public static void Run(string root,Action<string> log){
  Check(IntPtr.Size==8&&Native.df_feature_version()==225&&Native.df_abi_version()==1,"ABI");
  foreach(string mode in new[]{"strength","demolition"}){
   string stem=Path.Combine(root,mode);
   byte[] initial=File.ReadAllBytes(stem+".initial"),before=File.ReadAllBytes(stem+".before"),after=File.ReadAllBytes(stem+".after"),next=File.ReadAllBytes(stem+".expected");
   Check(BitConverter.ToUInt32(before,4)==172,"strict envelope");
   uint end;Native.Command[] commands;
   using(var f=File.OpenRead(stem+".journal"))using(var rd=new BinaryReader(f)){
    end=rd.ReadUInt32();uint count=rd.ReadUInt32();Check(count<=1000000&&f.Length==8L+20L*count,"journal length");
    commands=new Native.Command[checked((int)count)];for(int i=0;i<commands.Length;++i)commands[i]=new Native.Command{tick=rd.ReadUInt32(),kind=rd.ReadInt32(),a=rd.ReadInt32(),b=rd.ReadInt32(),c=rd.ReadInt32()};
   }
   Check(end==(mode=="strength"?44u:57u),"qualified boundary tick");
   IntPtr w=Native.df_load(before,(uint)before.Length),replay=IntPtr.Zero;
   try{
    Check(w!=IntPtr.Zero&&Native.df_get_strict_repair_claims(w)==1,"strict load");
    Same(w,before,"canonical before");
    Check(Native.df_journal_begin(w)==0&&Native.df_step(w,1)==0,"public boundary tick");Same(w,after,"boundary result");
    Check(Native.df_journal_count(w)==0&&Native.df_step(w,1)==0,"next tick");Same(w,next,"next result");
    Check(Native.df_journal_count(w)==0,"autonomous journal");
    replay=Native.df_replay(initial,(uint)initial.Length,commands,commands.Length,end);
    Check(replay!=IntPtr.Zero,"fresh replay");Same(replay,next,"fresh replay result");
    byte[] bad=(byte[])before.Clone();bad[bad.Length-1]^=1;
    IntPtr invalid=Native.df_load(bad,(uint)bad.Length);
    if(invalid!=IntPtr.Zero){Native.df_destroy(invalid);throw new Exception("2h: corrupt checkpoint accepted");}
    Same(w,next,"invalid input isolation");
    log("MANAGED_2H_BOUNDARY_PASS mode="+mode+" tick="+(end-1)+" envelope=172 replay=PASS");
   }finally{if(replay!=IntPtr.Zero)Native.df_destroy(replay);if(w!=IntPtr.Zero)Native.df_destroy(w);}
  }
  log("MANAGED_2H_ALL_BOUNDARIES_PASS 2/2");
 }
}
