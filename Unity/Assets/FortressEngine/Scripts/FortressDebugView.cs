using UnityEngine;
namespace FortressEngine {
 [RequireComponent(typeof(FortressSimulation))] public sealed class FortressDebugView:MonoBehaviour {
 FortressSimulation sim;
 void Awake(){sim=GetComponent<FortressSimulation>();}
 void OnGUI(){if(sim.Layer==null)return;GUILayout.BeginArea(new Rect(10,10,330,240),GUI.skin.box);GUILayout.Label($"Tick {sim.Stats.tick} | Food {sim.Stats.food} | Drink {sim.Stats.drink}");GUILayout.Label($"Stone {sim.Stats.stone} | Ore {sim.Stats.iron_ore} | Tools {sim.Stats.pickaxe}");if(GUILayout.Button("Designate east wall"))for(int y=0;y<sim.Height;y++)sim.Mine(sim.Width-1,y,sim.ViewLevel);if(GUILayout.Button("Smelt two iron bars"))sim.Produce(0,2);if(GUILayout.Button("Forge pickaxe"))sim.Produce(1,1);if(GUILayout.Button("Prepare meal"))sim.Produce(2,1);GUILayout.EndArea();}
 void OnDrawGizmos(){if(sim==null||sim.Layer==null)return;for(int y=0;y<sim.Height;y++)for(int x=0;x<sim.Width;x++){var t=sim.Layer[y*sim.Width+x];Gizmos.color=t.designation!=0?Color.yellow:t.material==1?Color.gray:t.material==2?new Color(.5f,.3f,.1f):new Color(.2f,.2f,.2f);Gizmos.DrawCube(new Vector3(x,sim.ViewLevel-.45f,y),new Vector3(.95f,t.material==0?.1f:.9f,.95f));}Gizmos.color=Color.cyan;foreach(var d in sim.Dwarves)if(d.z==sim.ViewLevel&&d.health>0)Gizmos.DrawSphere(FortressSimulation.UnityPosition(d),.3f);}
 }
}
