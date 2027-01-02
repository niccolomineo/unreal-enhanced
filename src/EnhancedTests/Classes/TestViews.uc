// Only for our own checks: looks from the places in the address (?Views=x,y,z,pitch,yaw;...), takes a picture of each and quits
class TestViews extends Mutator;
var string Views, Without, Next, After; // After: what to look at once the saved game is loaded
var transient bool Same; var bool Saved; // ?Next=Save: saves the game, loads it, writes down the textures
var int Count, Waited; var bool bTwice;
var float Since, Secs, Turn; // ?Turn=n: turns by so many degrees a second
var PlayerPawn P;
var rotator Aim;
function PostBeginPlay()
{
	Super.PostBeginPlay();
	Views = Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), "Views");
	Without = Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), "Without");
	// ?Next=+Map: goes there as through a door of the level. ?Next=Map: when done goes there, and writes down what every texture of the game looks like to the engine
	Next = Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), "Next");
	After = Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), "After");
	Secs = float(Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), "Secs"));
	Turn = float(Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), "Turn"));
	if (Next == "State") SetTimer(1.0, false);
	Log("TRIAL views " $ Views $ " without " $ Without);
}
function Timer()
{
	local Texture T;
	foreach AllObjects(class'Texture', T) Log("STATE " $ T $ " " $ T.bInvisible $ " " $ T.DetailTexture $ " " $ T.MacroTexture $ " " $ T.bTransparent $ " " $ (T.AnimNext == None && T.AnimCurrent != None && T.AnimCurrent != T) $ " " $ T.PortalModifier);
	Log("STATE end");
}
function float Cut(out string S, string Mark)
{
	local int I; local string R;
	I = InStr(S, Mark);
	if (I < 0) { R = S; S = ""; } else { R = Left(S, I); S = Mid(S, I + Len(Mark)); }
	return float(R);
}
function Tick(float Delta)
{
	local vector L; local rotator R; local string V; local int I; local Actor A;
	if (P == None) { foreach AllActors(class'PlayerPawn', P) break; if (P == None) return; Log("TRIAL starts at " $ P.Location $ " looking " $ P.ViewRotation); P.bHidden = true; P.SetCollision(false, false, false); P.bCollideWorld = false; P.GotoState('CheatFlying'); P.ReducedDamageType = 'All'; }
	if (Saved && !Same) { Saved = false; Next = "State"; Views = "0,0,0,0,0_0,0,0,0,0"; if (After != "") Views = After; Waited = 0; Log("TRIAL loaded"); SetTimer(1.0, false); return; }
	if (Saved) return;
	if (P.myHUD != None) P.myHUD.Crosshair = 99;
	if (P.Weapon != None) P.Weapon.bHideWeapon = true; if (P.myHUD != None) P.myHUD.HudMode = 5; P.ProgressTimeOut = 0;
	if (Count == 0 && Without != "") foreach AllActors(class'Actor', A) if (A.Mesh != None && Left(A.Mesh.Name, Len(Without)) ~= Without) A.DrawType = DT_None;
	if (Waited == 0)
	{
		if (Views == "") { Log("TRIAL done"); if (Next == "Save") { Saved = true; Same = true; P.ConsoleCommand("SaveGame 9"); P.ClientTravel("?load=9", TRAVEL_Absolute, false); return; } if (Left(Next, 1) == "+") { Views = "0,0,0,0,0_0,0,0,0,0"; P.ClientTravel(Mid(Next, 1), TRAVEL_Relative, true); Next = ""; Waited = 1; return; } if (Next == "" || Next == "State") P.ConsoleCommand("exit"); else { if (Left(Next, 1) == "-") Next = Mid(Next, 1) $ "?Mutator="; else Next = Next $ "?Mutator=UnrealEnhanced.Enhanced,"; Level.ServerTravel(Next $ "EnhancedTests.TestViews?Next=State?Views=0,0,0,0,0_0,0,0,0,0", false); Waited = 1; } return; }
		I = InStr(Views, "_"); if (I < 0) { V = Views; Views = ""; } else { V = Left(Views, I); Views = Mid(Views, I + 1); }
		L.X = Cut(V, ","); L.Y = Cut(V, ","); L.Z = Cut(V, ","); R.Pitch = int(Cut(V, ",")); R.Yaw = int(Cut(V, ","));
		P.SetLocation(L - P.EyeHeight * vect(0,0,1)); Aim = R; P.Velocity = vect(0,0,0);
		Count++;
	}
	Aim.Yaw += Turn * 182 * Delta;
	P.SetRotation(Aim); P.ViewRotation = Aim;
	Waited++;
	if (Waited == 1) Since = Level.TimeSeconds;
	if (Waited == 39 && Level.TimeSeconds < Since + Secs) Waited--; // ?Secs=n: looks for so long first, for what moves slowly
	if (Waited == 40) Since = Level.TimeSeconds;
	if (Waited == 100) { Log("TRIAL view " $ Count $ ": " $ 60.0 / (Level.TimeSeconds - Since) $ " fps"); P.ConsoleCommand("shot"); }
	if (Waited == 110)
	{
		Waited = 0;
		if (Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), "Pairs") == "1") { bTwice = !bTwice; if (bTwice) { Count++; Waited = 70; } } // each place twice
	}
}
