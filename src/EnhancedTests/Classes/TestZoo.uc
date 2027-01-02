// The game's creatures (left) next to ours (right), with the same pose: ?Zoo=model:sequence:moment:turn:distance:skin:lower by_...
class TestZoo extends Mutator;
var PlayerPawn P; var string S, W; var ZooThing A[2]; var int I, N; var vector Eye, X, Y, Z; var rotator R; var float Far, Low; var name Seq; var Mesh Shape; var bool bPlays;
function string Get(string Key) { return Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), Key); }
function string Cut(out string T, string Mark) { local int K; local string Q; K = InStr(T, Mark); if (K < 0) { Q = T; T = ""; return Q; } Q = Left(T, K); T = Mid(T, K + Len(Mark)); return Q; }
function Tick(float Delta) { if (P == None) return; P.SetLocation(Eye - P.EyeHeight * vect(0,0,1)); P.SetRotation(R); P.ViewRotation = R; P.Velocity = vect(0,0,0); }
auto state Testing
{
Begin:
	Sleep(0.5);
	foreach AllActors(class'PlayerPawn', P) break;
	P.bHidden = true; P.SetCollision(false, false, false); P.bCollideWorld = false; P.GotoState('CheatFlying'); P.ReducedDamageType = 'All'; P.myHUD.Crosshair = 99; P.myHUD.HudMode = 5; if (P.Weapon != None) P.Weapon.bHideWeapon = true;
	Eye = vect(5700,-7500,-1130); R = rot(0,57020,0); GetAxes(R, X, Y, Z); S = Get("Zoo"); bPlays = Get("Play") == "1"; Sleep(4);
	while (S != "")
	{
		W = Cut(S, "_"); N = 0;
		for (I = 0; I < 2; I++) A[I] = Spawn(class'ZooThing',,, Eye);
		Shape = Mesh(DynamicLoadObject("UnrealShare." $ Left(W, InStr(W, ":")), class'Mesh')); A[0].Mesh = Shape;
		Shape = Mesh(DynamicLoadObject("EnhancedLife.E" $ Cut(W, ":"), class'Mesh')); A[1].Mesh = Shape;
		SetPropertyText("Seq", Cut(W, ":"));
		for (I = 0; I < 2; I++) { A[I].AnimSequence = Seq; if (bPlays) A[I].LoopAnim(Seq, 1); }
		if (!bPlays) for (I = 0; I < 2; I++) A[I].AnimFrame = float(Left(W, InStr(W, ":")));
		Cut(W, ":"); I = int(Cut(W, ":")); Far = float(Cut(W, ":")); Low = float(Mid(W, InStr(W, ":") + 1)); if (InStr(W, ":") < 0) Low = 0; else W = Left(W, InStr(W, ":")); if (W != "") { A[0].Skin = Texture(DynamicLoadObject("UnrealShare." $ W, class'Texture')); A[1].Skin = Texture(DynamicLoadObject("EnhancedLife." $ W, class'Texture')); } if (Far == 0) Far = 150; Far *= 0.5; A[0].DrawScale = 0.5; A[1].DrawScale = 0.5;
		A[0].SetLocation(Eye + X * Far - Y * Far * 0.33 - Z * (Far * 0.05 + Low * 0.5)); A[1].SetLocation(Eye + X * Far + Y * Far * 0.33 - Z * (Far * 0.05 + Low * 0.5));
		A[0].SetRotation(rot(0,1,0) * (R.Yaw + 32768 + I)); A[1].SetRotation(A[0].Rotation);
		Log("TRIAL " $ A[0].Mesh $ " and " $ A[1].Mesh $ ", frames " $ A[0].AnimFrame $ " " $ A[1].AnimFrame $ " " $ A[1].HasAnim(Seq) $ " group " $ A[0].GetAnimGroup(Seq) $ " " $ A[1].GetAnimGroup(Seq) $ " rate " $ A[0].AnimRate $ " " $ A[1].AnimRate);
		if (Get("Same") == "1") // one after the other in the same place
		{
			A[0].SetLocation(Eye + X * Far - Y * Far * 0.2 - Z * (Far * 0.05 + Low * 0.5)); A[1].SetLocation(A[0].Location);
			A[1].bHidden = true; Sleep(0.4); P.ConsoleCommand("shot"); Sleep(0.1); A[1].bHidden = false; A[0].bHidden = true;
		}
		Sleep(0.5); P.ConsoleCommand("shot"); Sleep(0.2); A[0].Destroy(); A[1].Destroy();
	}
	Log("TRIAL zoo done"); P.ConsoleCommand("exit");
}
