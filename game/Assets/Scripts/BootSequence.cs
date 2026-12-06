using System;
using System.Collections;
using UnityEngine;
using UnityEngine.SceneManagement;

namespace Astralis
{
    public sealed class BootSequence : MonoBehaviour
    {
        enum Phase { Logo, Title, Loading }
        Phase phase;
        float started, progress, fade;
        GUIStyle logo, sub, button, info;
        bool loading, english;
        static readonly Color Ink = new Color(.93f,.96f,.96f);
        static readonly Color Accent = new Color(.80f,.90f,.83f);
        public static bool IsSmoke => Array.IndexOf(Environment.GetCommandLineArgs(), "-astralis-smoke") >= 0;
        public static bool English
        {
            get {
                var a=Environment.GetCommandLineArgs();
                int n=Array.IndexOf(a,"-astralis-lang");
                return n>=0&&n+1<a.Length&&a[n+1]=="en";
            }
        }
        void Awake()
        {
            english=English;
            Application.targetFrameRate=60;
            QualitySettings.vSyncCount=0;
            Cursor.visible=true;
            Cursor.lockState=CursorLockMode.None;
            started=Time.unscaledTime;
            var cam=new GameObject("ASTRALIS Boot Camera").AddComponent<Camera>();
            cam.clearFlags=CameraClearFlags.SolidColor;
            cam.backgroundColor=Color.black;
            cam.gameObject.AddComponent<AudioListener>();
        }
        void Start()
        {
            if(IsSmoke)StartCoroutine(Enter());
        }
        void Update()
        {
            if(phase==Phase.Logo && (Time.unscaledTime-started>3.1f || Input.GetKeyDown(KeyCode.Escape)))
            {
                phase=Phase.Title;
                started=Time.unscaledTime;
            }
            else if(phase==Phase.Title && (Input.GetKeyDown(KeyCode.Return)||Input.GetKeyDown(KeyCode.Space)))
                StartCoroutine(Enter());
        }
        IEnumerator Enter()
        {
            if(loading)yield break;
            loading=true;phase=Phase.Loading;started=Time.unscaledTime;fade=0;
            var op=SceneManager.LoadSceneAsync("Frontier");
            if(op==null){loading=false;phase=Phase.Title;yield break;}
            op.allowSceneActivation=false;
            while(op.progress<.9f){progress=Mathf.Clamp01(op.progress/.9f);yield return null;}
            progress=1;
            if(!IsSmoke)
            {
                float begin=Time.unscaledTime;
                while(Time.unscaledTime-begin<.38f)
                {
                    fade=Mathf.SmoothStep(0,1,(Time.unscaledTime-begin)/.38f);
                    yield return null;
                }
                fade=1;
                yield return null;
            }
            op.allowSceneActivation=true;
            while(!op.isDone)yield return null;
        }
        static GUIStyle Style(int size,Color color,FontStyle weight=FontStyle.Normal)
        {
            var s=new GUIStyle(GUI.skin.label){fontSize=size,alignment=TextAnchor.MiddleCenter,fontStyle=weight};
            s.normal.textColor=color;return s;
        }
        void Styles()
        {
            logo=Style(59,Ink,FontStyle.Bold);
            sub=Style(18,new Color(.72f,.78f,.79f));
            info=Style(14,new Color(.51f,.57f,.59f));
            button=Style(19,Ink,FontStyle.Bold);
        }
        static void Fill(Rect r,Color color)
        {
            var old=GUI.color;GUI.color=color;GUI.DrawTexture(r,Texture2D.whiteTexture);GUI.color=old;
        }
        static void Line(Vector2 a,Vector2 b,float width,Color color)
        {
            var matrix=GUI.matrix;var d=b-a;
            GUIUtility.RotateAroundPivot(Mathf.Atan2(d.y,d.x)*Mathf.Rad2Deg,a);
            Fill(new Rect(a.x,a.y-width*.5f,d.magnitude,width),color);
            GUI.matrix=matrix;
        }
        static void Emblem(float x,float y,float size,float alpha)
        {
            var p=new Vector2(x,y);
            Vector2 V(float xx,float yy)=>p+new Vector2(xx,yy)*size;
            var c=new Color(1,1,1,alpha);
            Line(V(0,-.5f),V(.42f,.22f),2,c);
            Line(V(.42f,.22f),V(0,.05f),2,c);
            Line(V(0,.05f),V(-.42f,.22f),2,c);
            Line(V(-.42f,.22f),V(0,-.5f),2,c);
            Line(V(0,-.29f),V(0,.05f),1.5f,c);
            Line(V(-.27f,.43f),V(0,.26f),1.5f,c);
            Line(V(0,.26f),V(.27f,.43f),1.5f,c);
        }
        static float Ease(float x)=>Mathf.SmoothStep(0,1,Mathf.Clamp01(x));
        bool Action(Rect r,string label)
        {
            bool hover=r.Contains(Event.current.mousePosition);
            Fill(r,hover?new Color(.14f,.18f,.18f):new Color(.045f,.055f,.06f));
            Fill(new Rect(r.x,r.y,r.width,1),hover?Accent:new Color(.37f,.42f,.42f));
            Fill(new Rect(r.x,r.yMax-1,r.width,1),new Color(.22f,.26f,.26f));
            GUI.Label(r,label,button);
            return GUI.Button(r,GUIContent.none,GUIStyle.none);
        }
        void OnGUI()
        {
            if(logo==null)Styles();
            Fill(new Rect(0,0,Screen.width,Screen.height),Color.black);
            var original=GUI.matrix;var previous=GUI.color;
            float scale=Mathf.Min(Screen.width/1600f,Screen.height/900f);
            GUI.matrix=Matrix4x4.TRS(new Vector3((Screen.width-1600*scale)/2,(Screen.height-900*scale)/2,0),Quaternion.identity,new Vector3(scale,scale,1));
            if(phase==Phase.Logo)
            {
                float time=Time.unscaledTime-started;
                float alpha=Ease(time/.8f)*Ease((3.1f-time)/.7f);
                Emblem(800,350,68,alpha);
                GUI.color=new Color(1,1,1,alpha);
                GUI.Label(new Rect(0,399,1600,91),"A S T R A L I S",logo);
                GUI.Label(new Rect(0,493,1600,32),"B E Y O N D   T H E   H O R I Z O N",sub);
            }
            else if(phase==Phase.Title)
            {
                float alpha=Ease((Time.unscaledTime-started)/.65f);
                Emblem(800,245,65,alpha);
                GUI.color=new Color(1,1,1,alpha);
                GUI.Label(new Rect(0,290,1600,95),"A S T R A L I S",logo);
                GUI.Label(new Rect(0,386,1600,35),"F I R S T   A W A K E N I N G",sub);
                GUI.color=Color.white;
                Fill(new Rect(745,442,110,1),new Color(.44f,.56f,.54f));
                if(Action(new Rect(620,535,360,61),english?"ENTER THE FRONTIER":"НАЧАТЬ ПУТЕШЕСТВИЕ"))StartCoroutine(Enter());
                if(Action(new Rect(700,615,200,45),english?"EXIT":"ВЫХОД"))Application.Quit();
                GUI.Label(new Rect(0,827,1600,32),"ASTRALIS  /  TECHNICAL PREVIEW  0.0.1",info);
            }
            else
            {
                Emblem(800,384,46,1);
                GUI.Label(new Rect(0,429,1600,45),english?"Preparing the world":"Подготовка мира",sub);
                // Only real scene loading progress, not a time-based fake percentage.
                Fill(new Rect(585,501,430,2),new Color(.16f,.19f,.19f));
                Fill(new Rect(585,501,430*progress,2),Accent);
                GUI.Label(new Rect(0,520,1600,38),Mathf.RoundToInt(progress*100)+"%",info);
                if(fade>0)Fill(new Rect(0,0,1600,900),new Color(0,0,0,fade));
            }
            GUI.color=previous;GUI.matrix=original;
        }
    }
}
