using System.Collections.Generic;
using UnityEngine;
namespace FortressEngine {
 [RequireComponent(typeof(FortressSimulation))] public sealed class FortressChunkView : MonoBehaviour {
 [SerializeField] Material material;
 [SerializeField] bool showTemperature;
 Native.ThermalTile[] thermalLayer; Native.PhaseTile[] phaseLayer; bool lastThermal,lastTemperature,lastPhases;
 FortressSimulation sim; ulong[] previous,current; int generation=-1,level=-1;
 readonly Dictionary<int,Mesh> meshes=new Dictionary<int,Mesh>();
 readonly Dictionary<int,GameObject> objects=new Dictionary<int,GameObject>();
 readonly Native.Tile[] tiles=new Native.Tile[4096];
 void Awake(){sim=GetComponent<FortressSimulation>();}
 void Clear(){foreach(var o in objects.Values)Destroy(o);foreach(var m in meshes.Values)Destroy(m);objects.Clear();meshes.Clear();previous=null;}
 void OnDisable(){Clear();}
 void LateUpdate(){if(sim.Layer==null||material==null)return;int nx=(sim.Width+15)/16,ny=(sim.Height+15)/16,nz=(sim.Levels+15)/16;
 bool thermal=sim.TryGetThermalStats(out var thermalStats)&&thermalStats.enabled!=0;
 bool phases=sim.TryGetPhaseStats(out var phaseStats)&&phaseStats.enabled!=0;
 if(previous==null||generation!=sim.WorldGeneration||level!=sim.ViewLevel||thermal!=lastThermal||showTemperature!=lastTemperature||phases!=lastPhases){lastPhases=phases;lastThermal=thermal;lastTemperature=showTemperature;Clear();generation=sim.WorldGeneration;level=sim.ViewLevel;previous=new ulong[nx*ny*nz];current=new ulong[previous.Length];}
 if(sim.CopyRevisions(current)!=current.Length)return;int cz=level/16;
 if(thermal){if(thermalLayer==null||thermalLayer.Length!=sim.Width*sim.Height)thermalLayer=new Native.ThermalTile[sim.Width*sim.Height];if(!sim.TryCopyThermalLayer(level,thermalLayer))return;}
 if(phases){if(phaseLayer==null||phaseLayer.Length!=sim.Width*sim.Height)phaseLayer=new Native.PhaseTile[sim.Width*sim.Height];if(!sim.TryCopyPhaseLayer(level,phaseLayer))return;}
 for(int cy=0;cy<ny;cy++)for(int cx=0;cx<nx;cx++){int id=(cz*ny+cy)*nx+cx;if(previous[id]==current[id])continue;if(sim.CopyChunk(cx,cy,cz,tiles)!=4096)continue;
 if(!meshes.TryGetValue(id,out var mesh)){mesh=new Mesh();meshes[id]=mesh;var o=new GameObject("Fortress chunk "+id);o.transform.SetParent(transform,false);o.AddComponent<MeshFilter>().sharedMesh=mesh;o.AddComponent<MeshRenderer>().sharedMaterial=material;objects[id]=o;}
 var v=new List<Vector3>();var indices=new List<int>();var colors=new List<Color>();
 for(int y=0;y<16&&cy*16+y<sim.Height;y++)for(int x=0;x<16&&cx*16+x<sim.Width;x++){var t=tiles[((level%16)*16+y)*16+x];float a=cx*16+x,b=cy*16+y,h=level+(t.material==0?-.45f:.45f);int k=v.Count;v.Add(new Vector3(a-.5f,h,b-.5f));v.Add(new Vector3(a-.5f,h,b+.5f));v.Add(new Vector3(a+.5f,h,b+.5f));v.Add(new Vector3(a+.5f,h,b-.5f));indices.AddRange(new[]{k,k+1,k+2,k,k+2,k+3});Color color=t.designation!=0?Color.yellow:t.material==0?Color.gray:new Color(.45f,.35f,.25f);if(sim.GenerationProfile==1&&t.designation==0){color=t.material==0?Color.gray:t.ore==1?new Color(.75f,.42f,.22f):t.ore==2?new Color(.18f,.19f,.22f):t.material==2?new Color(.56f,.39f,.22f):t.hardness>=12?new Color(.35f,.35f,.42f):t.hardness>=8?new Color(.54f,.54f,.59f):new Color(.67f,.64f,.57f);if(t.stairs!=0)color=new Color(.8f,.75f,.5f);}if(t.material==0&&t.water>0)color=Color.Lerp(color,new Color(.12f,.42f,.85f),t.water/7f);if(thermal){var th=thermalLayer[(cy*16+y)*sim.Width+cx*16+x];if(showTemperature){float delta=(float)th.temperature-293f;color=delta<0?Color.Lerp(color,new Color(.15f,.55f,.95f),Mathf.Clamp01(-delta/293f)):Color.Lerp(color,new Color(1f,.25f,.05f),Mathf.Clamp01(delta/800f));}if(th.magma>0)color=Color.Lerp(color,new Color(1f,.38f,.08f),.35f+.65f*th.magma/7f);}if(phases){var ph=phaseLayer[(cy*16+y)*sim.Width+cx*16+x];if(ph.rock>0)color=Color.Lerp(color,new Color(.23f,.22f,.27f),ph.rock/7f);if(ph.steam>0)color=Color.Lerp(color,new Color(.84f,.88f,.92f),.65f*ph.steam/7f);}for(int j=0;j<4;j++)colors.Add(color);}
 mesh.Clear();mesh.SetVertices(v);mesh.SetTriangles(indices,0);mesh.SetColors(colors);mesh.RecalculateNormals();previous[id]=current[id];}
 }
 }
}
