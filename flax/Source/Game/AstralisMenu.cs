using System;
using System.IO;
using System.Text;
using System.Diagnostics;
using FlaxEngine;
using FlaxEngine.GUI;
using Debug = FlaxEngine.Debug;

public sealed class AstralisMenu : Script
{
    private static readonly Color Ink = new Color(.93f,.96f,.95f,1);
    private static readonly Color Muted = new Color(.49f,.59f,.61f,1);
    private static readonly Color Accent = new Color(.76f,.88f,.72f,1);
    private static readonly Color Dark = new Color(.028f,.044f,.054f,1);
    private ContainerControl root, art;
    private Label logo, logoSub, logoEmblem, message;
    private TextBox nameBox;
    private ProfileStore store;
    private PlayerProfile profile;
    private string page = "boot";
    private bool english;
    private Stopwatch clock;
    private float oldWidth, oldHeight;
    private string T(string ru,string en) => english ? en : ru;
    private static Color C(float r,float g,float b,float a=1) => new Color(r,g,b,a);
    private static FontReference F(float size)
    {
        var f = new FontReference(Style.Current.FontMedium);
        f.Size = size;
        return f;
    }
    public override void OnStart()
    {
        var args = Environment.GetCommandLineArgs();
        bool smoke = Array.IndexOf(args,"-astralis-smoke") >= 0 || Engine.CommandLine.Contains("-astralis-smoke");
        if(smoke)
        {
            try
            {
                ProfileStore.SelfTest();
                if(!(Actor is UICanvas))throw new Exception("Startup canvas not attached.");
                Debug.Log("ASTRALIS_FLAX_READY");
                Engine.RequestExit(0);
            }
            catch(Exception e){Debug.LogError(e.ToString());Engine.RequestExit(12);}
            return;
        }
        english = Engine.CommandLine.Contains("-astralis-lang en") || Engine.CommandLine.Contains("-astralis-lang \"en\"");
        store = new ProfileStore(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData),"ASTRALIS","GameProfile"));
        try { profile=store.Load(); if(profile!=null)english=profile.English; }
        catch(Exception e){Debug.LogWarning("Profile unavailable: "+e.Message);}
        root = ((UICanvas)Actor).GUI;
        root.BackgroundColor=Color.Black;
        art = new ContainerControl(0,0,1600,900);
        art.Pivot=Float2.Zero;
        root.AddChild(art);
        clock=Stopwatch.StartNew();
        Boot();
        Layout();
    }
    private void Layout()
    {
        if(root==null || art==null)return;
        float w=root.Width,h=root.Height;
        if(w<=0||h<=0)return;
        if(w==oldWidth&&h==oldHeight)return;
        oldWidth=w;oldHeight=h;
        float s=Math.Min(w/1600f,h/900f);
        art.Scale=new Float2(s,s);
        art.Location=new Float2((w-1600*s)*.5f,(h-900*s)*.5f);
    }
    private void Clear(string next)
    {
        page=next;art.DisposeChildren();art.BackgroundColor=Color.Black;
        nameBox=null;message=null;logo=null;logoSub=null;logoEmblem=null;
    }
    private ContainerControl Block(float x,float y,float w,float h,Color color)
    {
        var p=new ContainerControl(x,y,w,h){BackgroundColor=color};
        art.AddChild(p);return p;
    }
    private Label Text(string text,float x,float y,float w,float h,float size,Color color,bool bold=false)
    {
        var label=new Label(x,y,w,h){Text=text,Font=F(size),TextColor=color,TextColorHighlighted=color,Bold=bold};
        art.AddChild(label);return label;
    }
    private Button Action(string text,float x,float y,float w,float h,System.Action onClick,bool primary=false)
    {
        var button=new Button(x,y,w,h)
        {
            Text=text,Font=F(21),Bold=true,BorderThickness=1,
            TextColor=primary?Dark:Ink,TextColorHighlighted=primary?Dark:Ink,
            BackgroundColor=primary?Accent:C(.07f,.10f,.12f),
            BackgroundColorHighlighted=primary?C(.89f,.97f,.83f):C(.13f,.19f,.20f),
            BackgroundColorSelected=C(.42f,.56f,.44f),
            BorderColor=primary?Accent:C(.25f,.37f,.37f),
            BorderColorHighlighted=Accent,BorderColorSelected=Accent
        };
        button.Clicked+=onClick;
        art.AddChild(button);return button;
    }
    private void Boot()
    {
        Clear("boot");
        logoEmblem=Text("◇",650,255,300,120,88,Color.White);
        logo=Text("A S T R A L I S",150,382,1300,95,67,Color.White,true);
        logoSub=Text("B E Y O N D   T H E   H O R I Z O N",200,483,1200,43,16,Color.White);
        clock.Restart();
    }
    private void Backdrop()
    {
        art.BackgroundColor=Dark;
        // Abstract identity elements, not a fake 3D world or borrowed game art.
        Block(0,0,1600,4,Accent);
        Block(42,95,1516,1,C(.16f,.25f,.27f));
        Block(42,810,1516,1,C(.16f,.25f,.27f));
        Block(72,170,1,580,C(.13f,.20f,.22f));
        Block(1528,170,1,580,C(.13f,.20f,.22f));
        Text("A S T R A L I S",48,24,390,56,30,Ink,true);
        Text("F I R S T   A W A K E N I N G",1020,25,520,55,14,Muted);
        Text("0.1.0   /   CLIENT FOUNDATION",52,835,430,36,13,Muted);
        Text("LOCAL PROFILE   •   WINDOWS",1100,835,442,36,13,Muted);
    }
    private void Entry()
    {
        Clear("entry");Backdrop();
        Text("◇",700,136,200,105,73,Accent);
        Text("A S T R A L I S",330,241,940,90,62,Ink,true);
        Text(T("ПРОБУЖДЕНИЕ НАЧИНАЕТСЯ","THE AWAKENING BEGINS"),440,334,720,45,19,Muted);
        Block(745,399,110,2,Accent);
        if(profile!=null)
        {
            Text(profile.Name,540,435,520,58,27,Ink,true);
            Text("UID  "+profile.Uid,520,493,560,35,16,Muted);
            Action(T("Продолжить","Continue"),590,550,420,65,Menu,true);
            Action(T("Изменить профиль","Edit profile"),590,633,420,48,Edit);
        }
        else
        {
            Action(T("Создать профиль","Create profile"),590,520,420,65,Edit,true);
            Text(T("Локальная учётная запись • без пароля","Local account • no password"),510,602,580,40,15,Muted);
        }
        Action(english?"RU":"EN",1370,731,72,48,()=>ChangeLanguage(Entry));
        Action(T("Выход","Exit"),1449,731,90,48,()=>Engine.RequestExit(0));
    }
    private void Edit()
    {
        Clear("profile");Backdrop();
        Block(505,189,590,515,C(.046f,.075f,.087f));
        Block(505,189,590,2,Accent);
        Text(T("ПРОФИЛЬ ИГРОКА","PLAYER PROFILE"),530,225,540,58,31,Ink,true);
        Text(T("Имя путешественника","Traveler name"),535,316,530,38,19,Muted);
        nameBox=new TextBox(false,575,365,450)
        {
            Height=55,MaxLength=24,Font=F(24),TextColor=Ink,
            BackgroundColor=C(.018f,.03f,.035f),BorderColor=C(.24f,.37f,.37f),
            BorderSelectedColor=Accent,Text=profile?.Name??""
        };
        art.AddChild(nameBox);
        message=Text(T("От 2 до 24 символов. Сохранение на этом ПК.","2–24 characters. Saved on this PC."),535,430,530,40,15,Muted);
        Action(T("Сохранить","Save"),575,488,450,59,Save,true);
        Action(T("Назад","Back"),575,567,450,49,Entry);
        Text(T("Серверный вход пока не подключён.","Online sign-in is not connected yet."),535,644,530,32,14,Muted);
    }
    private void Save()
    {
        try
        {
            string name=nameBox.Text.Trim();
            if(!ProfileStore.ValidName(name)){message.Text=T("Введите корректное имя из 2–24 символов.","Enter a valid name, 2–24 characters.");message.TextColor=C(1,.60f,.52f);return;}
            var next=new PlayerProfile{Uid=profile?.Uid??Guid.NewGuid().ToString("N").Substring(0,12).ToUpperInvariant(),Name=name,English=english};
            store.Save(next);profile=next;Menu();
        }
        catch(Exception e){Debug.LogWarning(e.Message);message.Text=T("Не удалось сохранить профиль.","Could not save your profile.");}
    }
    private void Menu()
    {
        if(profile==null){Entry();return;}
        Clear("menu");Backdrop();
        Text(T("ДОБРО ПОЖАЛОВАТЬ","WELCOME"),250,230,1100,56,18,Accent);
        Text(profile.Name,190,290,1220,106,65,Ink,true);
        Text("UID  "+profile.Uid,410,402,780,44,21,Muted);
        Block(540,480,520,1,C(.22f,.33f,.34f));
        Text(T("Мир ASTRALIS ещё создаётся","The world of ASTRALIS is still in development"),320,501,960,56,26,Ink);
        Text(T("В этой версии доступны профиль и настройки.","Profile and settings are available in this release."),350,557,900,42,18,Muted);
        Action(T("Настройки","Settings"),590,638,205,58,Settings);
        Action(T("Выйти из профиля","Sign out"),805,638,205,58,Entry);
        Action(T("Выход","Exit"),1370,731,169,48,()=>Engine.RequestExit(0));
    }
    private void ChangeLanguage(System.Action redraw)
    {
        bool before=english;
        english=!english;
        if(profile!=null)
        {
            var next=new PlayerProfile{Uid=profile.Uid,Name=profile.Name,English=english};
            try{store.Save(next);profile=next;}catch(Exception e){english=before;Debug.LogWarning(e.Message);}
        }
        redraw();
    }
    private void Settings()
    {
        Clear("settings");Backdrop();
        Block(505,218,590,456,C(.046f,.075f,.087f));
        Text(T("НАСТРОЙКИ","SETTINGS"),525,251,550,68,34,Ink,true);
        Text(T("Язык интерфейса","Interface language"),540,348,520,40,20,Muted);
        Action(english?"English  /  Русский":"Русский  /  English",575,397,450,61,()=>ChangeLanguage(Settings),true);
        Text(T("Настройки сохраняются в локальном профиле.","Preferences are saved in the local profile."),530,473,540,53,15,Muted);
        Action(T("Назад","Back"),575,558,450,55,Menu);
    }
    public override void OnUpdate()
    {
        if(root==null)return;
        Layout();
        if(page=="boot")
        {
            float t=(float)clock.Elapsed.TotalSeconds;
            float a=Math.Min(1,Math.Max(0,t/.75f))*Math.Min(1,Math.Max(0,(3.0f-t)/.65f));
            a=a*a*(3-2*a);
            var col=C(1,1,1,a);
            logo.TextColor=logo.TextColorHighlighted=col;
            logoSub.TextColor=logoSub.TextColorHighlighted=col;
            logoEmblem.TextColor=logoEmblem.TextColorHighlighted=col;
            if(t>=3)Entry();
        }
    }
    public override void OnDestroy()
    {
        if(art!=null){art.Dispose();art=null;}
    }
}

internal sealed class PlayerProfile
{
    public string Name,Uid;
    public bool English;
}
internal sealed class ProfileStore
{
    private readonly string path;
    public ProfileStore(string directory){path=Path.Combine(directory,"profile.txt");}
    public static bool ValidName(string name)
    {
        if(string.IsNullOrWhiteSpace(name)||name.Length<2||name.Length>24)return false;
        foreach(char c in name)if(char.IsControl(c)||char.IsSurrogate(c))return false;
        return true;
    }
    private static bool ValidUid(string uid)
    {
        if(uid==null||uid.Length!=12)return false;
        foreach(char c in uid)if(!Uri.IsHexDigit(c))return false;
        return true;
    }
    public PlayerProfile Load()
    {
        if(!File.Exists(path))return null;
        if(new FileInfo(path).Length>4096)throw new IOException("Invalid profile size");
        var lines=File.ReadAllLines(path,Encoding.UTF8);
        if(lines.Length!=3||!ValidUid(lines[0])||!ValidName(lines[1])||(lines[2]!="ru"&&lines[2]!="en"))
            throw new IOException("Invalid profile format");
        return new PlayerProfile{Uid=lines[0],Name=lines[1],English=lines[2]=="en"};
    }
    public void Save(PlayerProfile p)
    {
        if(!ValidUid(p.Uid)||!ValidName(p.Name))throw new ArgumentException("Invalid profile");
        Directory.CreateDirectory(Path.GetDirectoryName(path));
        string temp=path+"."+Guid.NewGuid().ToString("N")+".tmp";
        try
        {
            File.WriteAllLines(temp,new[]{p.Uid,p.Name,p.English?"en":"ru"},new UTF8Encoding(false));
            if(File.Exists(path))File.Replace(temp,path,path+".bak");else File.Move(temp,path);
        }
        finally{if(File.Exists(temp))File.Delete(temp);}
    }
    public static void SelfTest()
    {
        string dir=Path.Combine(Path.GetTempPath(),"AstralisProfileTest-"+Guid.NewGuid().ToString("N"));
        try
        {
            var store=new ProfileStore(dir);
            if(store.Load()!=null)throw new Exception("New profile not empty");
            store.Save(new PlayerProfile{Uid="0123456789AB",Name="Путешественник",English=false});
            var p=store.Load();
            if(p.Name!="Путешественник"||p.English||p.Uid!="0123456789AB")throw new Exception("Profile roundtrip failed");
            p.Name="Traveler";p.English=true;store.Save(p);p=store.Load();
            if(!p.English||p.Name!="Traveler"||p.Uid!="0123456789AB")throw new Exception("Profile update failed");
            if(ValidName("a")||ValidName("test\nname"))throw new Exception("Invalid name accepted");
        }
        finally{if(Directory.Exists(dir))Directory.Delete(dir,true);}
    }
}
