using System;
using System.IO;
using UnityEditor;
using UnityEditor.Build.Reporting;
using UnityEditor.Build;
using UnityEditor.SceneManagement;
using UnityEngine;
using UnityEngine.Rendering;
using UnityEngine.SceneManagement;

namespace Astralis.Editor
{
    // This first build deliberately uses the built-in pipeline to isolate
    // activation, boot, loading and distribution. HDRP is a later milestone.
    public static class AstralisBuild
    {
        public static void Build()
        {
            Directory.CreateDirectory("Assets/Scenes");
            Directory.CreateDirectory("Assets/Resources");
            AssetDatabase.Refresh();
            if(AssetDatabase.LoadAssetAtPath<Material>("Assets/Resources/WorldMaterial.mat")==null)
                AssetDatabase.CreateAsset(new Material(Shader.Find("Standard")), "Assets/Resources/WorldMaterial.mat");
            AssetDatabase.SaveAssets();
            PlayerSettings.companyName = "ASTRALIS";
            PlayerSettings.productName = "ASTRALIS";
            PlayerSettings.bundleVersion = "0.0.1";
            PlayerSettings.SetApplicationIdentifier(NamedBuildTarget.Standalone, "com.astralis.game");
            PlayerSettings.defaultScreenWidth = 1280;
            PlayerSettings.defaultScreenHeight = 720;
            PlayerSettings.fullScreenMode = FullScreenMode.FullScreenWindow;
            PlayerSettings.runInBackground = false;
            PlayerSettings.SplashScreen.show = false;
            PlayerSettings.SetUseDefaultGraphicsAPIs(BuildTarget.StandaloneWindows64, false);
            PlayerSettings.SetGraphicsAPIs(BuildTarget.StandaloneWindows64, new[]{GraphicsDeviceType.Direct3D11,GraphicsDeviceType.Direct3D12});
            PlayerSettings.SetScriptingBackend(NamedBuildTarget.Standalone, ScriptingImplementation.Mono2x);
            var boot = EditorSceneManager.NewScene(NewSceneSetup.EmptyScene, NewSceneMode.Single);
            new GameObject("ASTRALIS Boot").AddComponent<Astralis.BootSequence>();
            EditorSceneManager.SaveScene(boot, "Assets/Scenes/Boot.unity");
            var world = EditorSceneManager.NewScene(NewSceneSetup.EmptyScene, NewSceneMode.Single);
            new GameObject("Frontier technical scene").AddComponent<Astralis.Frontier>();
            EditorSceneManager.SaveScene(world, "Assets/Scenes/Frontier.unity");
            EditorBuildSettings.scenes = new[]{
                new EditorBuildSettingsScene("Assets/Scenes/Boot.unity",true),
                new EditorBuildSettingsScene("Assets/Scenes/Frontier.unity",true)
            };
            string output = "build/StandaloneWindows64/ASTRALIS.exe";
            var args = Environment.GetCommandLineArgs();
            for(int i=0;i<args.Length-1;i++)
                if(args[i]=="-customBuildPath") output=args[i+1];
            if(Directory.Exists(output)||!output.EndsWith(".exe",StringComparison.OrdinalIgnoreCase))
                output=Path.Combine(output,"ASTRALIS.exe");
            Directory.CreateDirectory(Path.GetDirectoryName(output));
            var report = BuildPipeline.BuildPlayer(new BuildPlayerOptions{
                scenes = new[]{"Assets/Scenes/Boot.unity","Assets/Scenes/Frontier.unity"},
                locationPathName = output,
                target = BuildTarget.StandaloneWindows64,
                options = BuildOptions.None
            });
            if(report.summary.result!=BuildResult.Succeeded)
                throw new Exception("ASTRALIS build failed: "+report.summary.result);
            Debug.Log("ASTRALIS build completed: "+output);
        }
    }
}
