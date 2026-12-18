// Host-only Unity surface: the actual component and P/Invoke code are compiled
// unchanged against these minimal stand-ins. NOT a Unity player qualification.
using System;
namespace UnityEngine {
 [AttributeUsage(AttributeTargets.Field)] public sealed class SerializeField : Attribute {}
 public class MonoBehaviour { public bool enabled=true; }
 public static class Time { public static float unscaledDeltaTime; }
 public static class Debug {
  public static void LogException(Exception error, object context) { throw new Exception("component exception",error); }
  public static void LogError(object message, object context) { throw new Exception(message.ToString()); }
 }
 public struct Vector3 { public float x,y,z; public Vector3(float x,float y,float z){this.x=x;this.y=y;this.z=z;} }
}
