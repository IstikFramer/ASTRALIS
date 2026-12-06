using UnityEngine;
using UnityEngine.SceneManagement;
using System.Collections;

namespace Astralis
{
    // Test geometry is explicitly not final character or environment art.
    public sealed class Frontier : MonoBehaviour
    {
        CharacterController player;
        Transform avatar, target, sword;
        Camera view;
        Material ground, stone, grass, pale, steel, enemyMat, water;
        float arrival;
        float yaw=35,pitch=18,vertical,attack,hitCooldown,enemyAttack,health=100,enemyHealth=100;
        bool paused, dead, struck, enemyAlive=true;
        Vector3 spawn;
        const int WorldSize=160;
        static float Height(float x,float z)
        {
            float hills=Mathf.PerlinNoise(x*.018f+4,z*.018f+8)*6+Mathf.PerlinNoise(x*.05f+20,z*.05f+2)*1.3f;
            float clear=1-Mathf.SmoothStep(0,1,Mathf.InverseLerp(6,23,new Vector2(x,z).magnitude));
            return Mathf.Lerp(hills,3.8f,clear);
        }
        Material Mat(Color c)
        {
            var m=new Material(Resources.Load<Material>("WorldMaterial"));m.color=c;return m;
        }
        GameObject Shape(PrimitiveType type,string label,Vector3 position,Vector3 scale,Material material,Transform parent=null,bool collision=false)
        {
            var g=GameObject.CreatePrimitive(type);g.name=label;
            if(parent)g.transform.SetParent(parent,false);
            g.transform.localPosition=position;g.transform.localScale=scale;
            g.GetComponent<Renderer>().sharedMaterial=material;
            if(!collision){var col=g.GetComponent<Collider>();if(col)Destroy(col);}
            return g;
        }
        void Awake()
        {
            ground=Mat(new Color(.24f,.39f,.29f));stone=Mat(new Color(.32f,.38f,.4f));grass=Mat(new Color(.19f,.32f,.23f));
            pale=Mat(new Color(.67f,.78f,.77f));steel=Mat(new Color(.19f,.25f,.31f));enemyMat=Mat(new Color(.63f,.28f,.22f));water=Mat(new Color(.17f,.36f,.42f));
            RenderSettings.ambientLight=new Color(.39f,.45f,.5f);
            RenderSettings.fog=true;RenderSettings.fogColor=new Color(.59f,.69f,.75f);RenderSettings.fogMode=FogMode.ExponentialSquared;RenderSettings.fogDensity=.009f;
            var sun=new GameObject("Sun").AddComponent<Light>();sun.type=LightType.Directional;sun.intensity=1.2f;sun.color=new Color(1,.89f,.72f);sun.shadows=LightShadows.Soft;sun.transform.rotation=Quaternion.Euler(43,-37,0);
            BuildTerrain();
            var rng=new System.Random(4128);
            for(int i=0;i<110;i++){
                float x=(float)rng.NextDouble()*145-72.5f,z=(float)rng.NextDouble()*145-72.5f;
                if(new Vector2(x,z).magnitude<16)continue;
                float y=Height(x,z),size=.75f+(float)rng.NextDouble()*.75f;
                Shape(PrimitiveType.Cylinder,"Tree trunk",new Vector3(x,y+size*1.3f,z),new Vector3(.25f,size*1.3f,.25f),stone);
                Shape(PrimitiveType.Sphere,"Canopy",new Vector3(x,y+size*3,z),new Vector3(size*2,size*2.7f,size*2),grass);
            }
            for(int i=0;i<9;i++){
                float x=-14+i*3.2f,z=15;float y=Height(x,z);
                Shape(PrimitiveType.Cube,"Ruin pillar",new Vector3(x,y+2,z),new Vector3(1.2f,4,1.2f),stone,null,true);
                Shape(PrimitiveType.Cube,"Pillar cap",new Vector3(x,y+4.15f,z),new Vector3(1.65f,.35f,1.65f),pale);
            }
            spawn=new Vector3(0,Height(0,0)+.1f,0);
            var p=new GameObject("Training avatar");p.transform.position=spawn;
            player=p.AddComponent<CharacterController>();player.height=1.9f;player.radius=.34f;player.center=new Vector3(0,.95f,0);
            avatar=new GameObject("Temporary training armor").transform;avatar.SetParent(p.transform,false);
            Shape(PrimitiveType.Capsule,"Torso",new Vector3(0,1.12f,0),new Vector3(.57f,.44f,.38f),pale,avatar);
            Shape(PrimitiveType.Sphere,"Helmet",new Vector3(0,1.72f,0),new Vector3(.43f,.47f,.42f),steel,avatar);
            for(int side=-1;side<=1;side+=2){
                Shape(PrimitiveType.Capsule,"Leg",new Vector3(side*.15f,.46f,0),new Vector3(.23f,.38f,.24f),steel,avatar);
                Shape(PrimitiveType.Capsule,"Arm",new Vector3(side*.35f,1.1f,0),new Vector3(.16f,.31f,.17f),pale,avatar);
            }
            sword=new GameObject("Training blade").transform;sword.SetParent(avatar,false);sword.localPosition=new Vector3(.43f,1.05f,.15f);
            Shape(PrimitiveType.Cube,"Blade",new Vector3(0,0,.51f),new Vector3(.07f,.06f,1.02f),pale,sword);
            var e=Shape(PrimitiveType.Capsule,"Training sentry",new Vector3(0,Height(0,9)+.9f,9),new Vector3(.9f,.9f,.9f),enemyMat,null,true);
            target=e.transform;
            view=new GameObject("Third-person camera").AddComponent<Camera>();view.tag="MainCamera";view.clearFlags=CameraClearFlags.SolidColor;view.backgroundColor=RenderSettings.fogColor;view.fieldOfView=65;view.farClipPlane=260;
            view.gameObject.AddComponent<AudioListener>();
            Cursor.lockState=CursorLockMode.Locked;Cursor.visible=false;
            arrival=Time.unscaledTime;
        }
        IEnumerator Start()
        {
            if(!BootSequence.IsSmoke)yield break;
            yield return null;
            yield return null;
            bool ok=player!=null&&view!=null&&avatar!=null&&target!=null&&GameObject.Find("Terrain").GetComponent<MeshCollider>()!=null;
            Debug.Log(ok?"ASTRALIS_WORLD_READY":"ASTRALIS_WORLD_FAILED");
            Application.Quit(ok?0:12);
        }
        void BuildTerrain()
        {
            const int n=81;
            var vertices=new Vector3[n*n];var uv=new Vector2[n*n];var tris=new int[(n-1)*(n-1)*6];int t=0;
            for(int z=0;z<n;z++)for(int x=0;x<n;x++){
                float xx=(x/(float)(n-1)-.5f)*WorldSize,zz=(z/(float)(n-1)-.5f)*WorldSize;
                int k=z*n+x;vertices[k]=new Vector3(xx,Height(xx,zz),zz);uv[k]=new Vector2(x,z);
                if(x<n-1&&z<n-1){tris[t++]=k;tris[t++]=k+n;tris[t++]=k+1;tris[t++]=k+1;tris[t++]=k+n;tris[t++]=k+n+1;}
            }
            var m=new Mesh{name="Frontier terrain"};m.vertices=vertices;m.uv=uv;m.triangles=tris;m.RecalculateNormals();m.RecalculateBounds();
            var g=new GameObject("Terrain");g.AddComponent<MeshFilter>().sharedMesh=m;g.AddComponent<MeshRenderer>().sharedMaterial=ground;g.AddComponent<MeshCollider>().sharedMesh=m;
        }
        void Update()
        {
            if(BootSequence.IsSmoke)return;
            if(Input.GetKeyDown(KeyCode.Escape)){paused=!paused;Cursor.lockState=paused?CursorLockMode.None:CursorLockMode.Locked;Cursor.visible=paused;}
            if(paused)return;
            if(dead){if(Input.GetKeyDown(KeyCode.R)){SceneManager.LoadScene("Frontier");}return;}
            yaw+=Input.GetAxisRaw("Mouse X")*2.8f;pitch=Mathf.Clamp(pitch-Input.GetAxisRaw("Mouse Y")*2.8f,-15,65);
            Vector3 local=new Vector3((Input.GetKey(KeyCode.D)?1:0)-(Input.GetKey(KeyCode.A)?1:0),0,(Input.GetKey(KeyCode.W)?1:0)-(Input.GetKey(KeyCode.S)?1:0));
            Vector3 move=Quaternion.Euler(0,yaw,0)*Vector3.ClampMagnitude(local,1);
            if(move.sqrMagnitude>.01f)avatar.rotation=Quaternion.Slerp(avatar.rotation,Quaternion.LookRotation(move),Time.deltaTime*14);
            if(player.isGrounded){vertical=-2;if(Input.GetKeyDown(KeyCode.Space))vertical=6.5f;}else vertical-=20*Time.deltaTime;
            player.Move((move*(Input.GetKey(KeyCode.LeftShift)?7.4f:4.6f)+Vector3.up*vertical)*Time.deltaTime);
            var pos=player.transform.position;
            if(pos.y<-5||Mathf.Abs(pos.x)>76||Mathf.Abs(pos.z)>76){player.enabled=false;player.transform.position=spawn;player.enabled=true;vertical=0;}
            if(Input.GetMouseButtonDown(0)&&attack<=0){attack=.46f;struck=false;}
            if(attack>0){
                attack-=Time.deltaTime;float p=1-Mathf.Max(0,attack)/.46f;sword.localRotation=Quaternion.Euler(0,-95+190*p,0);
                if(!struck&&p>.42f){struck=true;if(enemyAlive&&Vector3.Distance(target.position,player.transform.position+Vector3.up)<2.7f){enemyHealth-=34;if(enemyHealth<=0){enemyAlive=false;target.gameObject.SetActive(false);}}}
            }else sword.localRotation=Quaternion.identity;
            if(enemyAlive){
                var delta=player.transform.position-target.position;delta.y=0;float d=delta.magnitude;
                if(d<14&&d>1.8f){target.position+=delta.normalized*Time.deltaTime*1.6f;var ep=target.position;ep.y=Height(ep.x,ep.z)+.9f;target.position=ep;}
                enemyAttack-=Time.deltaTime;
                if(d<2.1f&&enemyAttack<=0){enemyAttack=1.4f;health-=12;hitCooldown=.25f;if(health<=0){dead=true;health=0;}}
            }
            hitCooldown=Mathf.Max(0,hitCooldown-Time.deltaTime);
        }
        void LateUpdate()
        {
            if(!view||!player)return;
            Vector3 focus=player.transform.position+Vector3.up*1.35f;
            Quaternion rotation=Quaternion.Euler(pitch,yaw,0);
            Vector3 offset=rotation*new Vector3(0,.2f,-4.8f);
            if(Physics.SphereCast(focus,.15f,offset.normalized,out RaycastHit hit,offset.magnitude,Physics.DefaultRaycastLayers,QueryTriggerInteraction.Ignore)&&hit.collider!=player)offset=offset.normalized*Mathf.Max(.45f,hit.distance-.15f);
            view.transform.position=focus+offset;view.transform.LookAt(focus);
        }
        void OnGUI()
        {
            GUI.Box(new Rect(18,18,320,83),"ASTRALIS  /  TECHNICAL FRONTIER");
            GUI.Label(new Rect(32,42,290,24),"Health "+Mathf.RoundToInt(health)+"  |  Sentry "+Mathf.Max(0,Mathf.RoundToInt(enemyHealth)));
            GUI.Label(new Rect(32,65,290,24),"WASD / Shift / Space / Mouse / LMB");
            if(dead)GUI.Box(new Rect(Screen.width/2-160,Screen.height/2-35,320,70),"Training failed — press R to restart");
            if(paused){
                float x=Screen.width/2-130,y=Screen.height/2-90;GUI.Box(new Rect(x,y,260,180),"PAUSED");
                if(GUI.Button(new Rect(x+30,y+35,200,35),"Resume")){paused=false;Cursor.lockState=CursorLockMode.Locked;Cursor.visible=false;}
                if(GUI.Button(new Rect(x+30,y+78,200,35),"Main menu"))SceneManager.LoadScene("Boot");
                if(GUI.Button(new Rect(x+30,y+121,200,35),"Exit"))Application.Quit();
            }
            float black=1-Mathf.SmoothStep(0,1,Mathf.Clamp01((Time.unscaledTime-arrival)/.8f));
            if(black>0)
            {
                Color previous=GUI.color;
                GUI.color=new Color(0,0,0,black);
                GUI.DrawTexture(new Rect(0,0,Screen.width,Screen.height),Texture2D.whiteTexture);
                GUI.color=previous;
            }
        }
    }
}
