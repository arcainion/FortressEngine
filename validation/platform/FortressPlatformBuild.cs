// Staged under Assets/Editor in a disposable Unity project; no package dependency.
using System;
using System.IO;
using UnityEditor;
using UnityEditor.Build.Reporting;
using UnityEditor.Build;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.SceneManagement;
public static class FortressPlatformBuild {
    static string Arg(string name) { var a=Environment.GetCommandLineArgs();int i=Array.IndexOf(a,name);if(i<0||i+1>=a.Length)throw new Exception("Missing "+name);return a[i+1]; }
    public static void Build() {
        if(Application.platform!=RuntimePlatform.WindowsEditor)throw new Exception("Windows Unity Editor required");
        if(!BuildPipeline.IsBuildTargetSupported(BuildTargetGroup.Standalone,BuildTarget.StandaloneWindows64))throw new Exception("Windows x64 build support is not installed");
        string output=Arg("-fePlayer"), evidence=Arg("-feBuildEvidence");
        var plugin=AssetImporter.GetAtPath("Assets/Plugins/x86_64/FortressEngine.dll") as PluginImporter;
        if(plugin==null)throw new Exception("Native plugin was not imported");
        plugin.SetCompatibleWithAnyPlatform(false);plugin.SetCompatibleWithEditor(true);plugin.SetEditorData("OS","Windows");plugin.SetEditorData("CPU","x86_64");plugin.SetCompatibleWithPlatform(BuildTarget.StandaloneWindows64,true);plugin.SetPlatformData(BuildTarget.StandaloneWindows64,"CPU","x86_64");plugin.SaveAndReimport();
        PlayerSettings.SetScriptingBackend(NamedBuildTarget.Standalone,ScriptingImplementation.Mono2x);
        PlayerSettings.runInBackground=true;
        var scene=EditorSceneManager.NewScene(NewSceneSetup.EmptyScene,NewSceneMode.Single);
        new GameObject("FortressPlatformSmoke").AddComponent<FortressPlatformSmoke>();
        const string scenePath="Assets/FortressPlatformQualification.unity";
        if(!EditorSceneManager.SaveScene(scene,scenePath))throw new Exception("Scene save failed");
        Directory.CreateDirectory(Path.GetDirectoryName(output));
        var report=BuildPipeline.BuildPlayer(new BuildPlayerOptions{scenes=new[]{scenePath},locationPathName=output,target=BuildTarget.StandaloneWindows64,options=BuildOptions.None});
        if(report.summary.result!=BuildResult.Succeeded||!File.Exists(output))throw new Exception("Player build failed: "+report.summary.result);
        File.WriteAllText(evidence,"UNITY_WINDOWS_PLAYER_BUILD_PASS\nUnity="+Application.unityVersion+"\nBackend=Mono\n");
        Debug.Log("UNITY_WINDOWS_PLAYER_BUILD_PASS");
    }
}
