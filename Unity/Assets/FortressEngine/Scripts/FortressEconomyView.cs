using UnityEngine;
namespace FortressEngine {
 // Diagnostic-only view. Snapshots are read on simulation events, never in Gizmo rendering.
 [RequireComponent(typeof(FortressSimulation))]
 public sealed class FortressEconomyView : MonoBehaviour {
  FortressSimulation simulation;
  Native.Item[] items = new Native.Item[0];
  Native.Stockpile[] piles = new Native.Stockpile[0];
  Native.Construction[] jobs = new Native.Construction[0];
  Native.Farm[] farms = new Native.Farm[0];
  Native.Point[] workshops = new Native.Point[0];
  void OnEnable(){simulation=GetComponent<FortressSimulation>();simulation.SnapshotChanged+=Capture;Capture();}
  void OnDisable(){if(simulation!=null)simulation.SnapshotChanged-=Capture;}
  void Capture(){items=simulation.CopyItems();piles=simulation.CopyStockpiles();jobs=simulation.CopyConstruction();workshops=simulation.CopyWorkshops();farms=simulation.CopyFarms();}
  void OnDrawGizmos(){if(simulation==null)return;
   foreach(var p in piles){if(p.z!=simulation.ViewLevel)continue;Gizmos.color=p.occupied!=0?new Color(.3f,.5f,.4f):Color.green;Gizmos.DrawWireCube(new Vector3(p.x,p.z+.04f,p.y),new Vector3(.9f,.08f,.9f));}
   foreach(var f in farms){if(f.z!=simulation.ViewLevel)continue;Gizmos.color=f.state==2?new Color(.2f,.65f,.2f):f.state==1?Color.yellow:new Color(.5f,.32f,.12f);Gizmos.DrawWireCube(new Vector3(f.x,f.z+.05f,f.y),new Vector3(.95f,.1f,.95f));if(f.state==2){float progress=1f-Mathf.Clamp01(f.remaining/120f);Gizmos.DrawCube(new Vector3(f.x,f.z+.15f+progress*.25f,f.y),new Vector3(.18f,.2f+progress*.5f,.18f));}}
   foreach(var p in workshops){if(p.z!=simulation.ViewLevel)continue;Gizmos.color=new Color(.6f,.4f,.2f);Gizmos.DrawWireCube(new Vector3(p.x,p.z+.25f,p.y),new Vector3(.9f,.5f,.9f));}
   foreach(var j in jobs){if(j.z!=simulation.ViewLevel)continue;Gizmos.color=Color.yellow;Gizmos.DrawWireCube(new Vector3(j.x,j.z+.5f,j.y),Vector3.one*.8f);}
   foreach(var item in items){if(item.z!=simulation.ViewLevel||item.state==8)continue;Gizmos.color=item.type==2?new Color(.75f,.4f,.2f):item.type==3?Color.white:item.type==4?new Color(.65f,.8f,.9f):item.type==5?new Color(.18f,.18f,.18f):item.type==6?new Color(.65f,.7f,.75f):item.type==7?new Color(.8f,.6f,.25f):item.type==8?new Color(.8f,.7f,.3f):item.type==9?new Color(.3f,.8f,.2f):item.type==10?new Color(.9f,.75f,.4f):item.type==11?new Color(.3f,.65f,.95f):Color.gray;Gizmos.DrawCube(new Vector3(item.x,item.z+((item.state==2||item.state==6)?.9f:.2f),item.y),Vector3.one*.22f);}
  }
 }
}
