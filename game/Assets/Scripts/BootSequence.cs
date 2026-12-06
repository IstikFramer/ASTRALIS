using System.Collections;
using UnityEngine;
using UnityEngine.SceneManagement;
using UnityEngine.Rendering;

namespace Astralis
{
    public sealed class BootSequence : MonoBehaviour
    {
        enum Phase { Logo, Title, Loading }
        Phase phase;
        float started, progress;
        GUIStyle logo, sub, button, info;
        Texture2D pixel;
        bool loading;
        void Awake()
        {
            Application.targetFrameRate=60;
            QualitySettings.vSyncCount=0;
            Cursor.visible=true;
            Cursor.lockState=CursorLockMode.None;
            started=Time.unscaledTime;
            pixel=Texture2D.whiteTexture;
            var cameraObject=new GameObject("Boot camera");
            var cam=cameraObject.AddComponent<Camera>();
            cam.clearFlags=CameraClearFlags.SolidColor;
            cam.backgroundColor=new Color(.025f,.038f,.055f);
            cameraObject.AddComponent<AudioListener>();
        }
        void Update()
        {
            if(phase==Phase.Logo && Time.unscaledTime-started>2.6f)
            {
                phase=Phase.Title;
                started=Time.unscaledTime;
            }
        }
        IEnumerator Enter()
        {
            if(loading) yield break;
            loading=true; phase=Phase.Loading;
            var op=SceneManager.LoadSceneAsync("Frontier");
            if(op==null){loading=false;phase=Phase.Title;yield break;}
            while(!op.isDone){progress=Mathf.Clamp01(op.progress/.9f);yield return null;}
        }
        void Styles()
        {
            logo=new GUIStyle(GUI.skin.label){fontSize=50,alignment=TextAnchor.MiddleCenter,fontStyle=FontStyle.Bold};
            logo.normal.textColor=Color.white;
            sub=new GUIStyle(GUI.skin.label){fontSize=14,alignment=TextAnchor.MiddleCenter};
            sub.normal.textColor=new Color(.75f,.81f,.82f);
            info=new GUIStyle(sub){fontSize=12};
            button=new GUIStyle(GUI.skin.button){fontSize=20,alignment=TextAnchor.MiddleCenter};
        }
        void Rect(Rect r,Color color){var old=GUI.color;GUI.color=color;GUI.DrawTexture(r,pixel);GUI.color=old;}
        void OnGUI()
        {
            if(logo==null)Styles();
            float w=Screen.width,h=Screen.height;
            GUI.matrix=Matrix4x4.TRS(Vector3.zero,Quaternion.identity,new Vector3(w/1280f,h/720f,1));
            Rect(new Rect(0,0,1280,720),new Color(.025f,.038f,.055f));
            var old=GUI.color;
            if(phase==Phase.Logo)
            {
                float t=Time.unscaledTime-started;
                GUI.color=new Color(1,1,1,Mathf.Clamp01(t/.55f)*Mathf.Clamp01((2.6f-t)/.55f));
                GUI.Label(new Rect(0,270,1280,90),"A S T R A L I S",logo);
                GUI.Label(new Rect(0,362,1280,30),"BEYOND THE HORIZON",sub);
            }
            else
            {
                GUI.Label(new Rect(0,165,1280,90),"A S T R A L I S",logo);
                GUI.Label(new Rect(0,250,1280,30),"FIRST AWAKENING",sub);
                Rect(new Rect(590,301,100,1),new Color(.65f,.78f,.73f));
                if(phase==Phase.Title)
                {
                    if(GUI.Button(new Rect(510,410,260,52),"Enter the frontier",button))StartCoroutine(Enter());
                    if(GUI.Button(new Rect(570,478,140,38),"Exit"))Application.Quit();
                }
                else
                {
                    GUI.Label(new Rect(0,440,1280,28),"Loading world  "+Mathf.RoundToInt(progress*100)+"%",sub);
                    Rect(new Rect(420,478,440,3),new Color(.2f,.25f,.28f));
                    Rect(new Rect(420,478,440*progress,3),new Color(.8f,.93f,.77f));
                }
                GUI.Label(new Rect(0,645,1280,25),"TECHNICAL BUILD  0.0.1  /  NOT FINAL ART",info);
            }
            GUI.color=old;
            GUI.matrix=Matrix4x4.identity;
        }
    }
}
