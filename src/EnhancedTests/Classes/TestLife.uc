// Which models the level's creatures have (?Tour=1: a look at each body, where it lies); then some of them are shot, and some torn apart: pictures, and the models of what is left
class TestLife extends Mutator;
var PlayerPawn P; var vector Eye, X, Y, Z; var rotator R; var int I, K; var Pawn N; var class<Pawn> Kind[6]; var bool bHold; var Carcass C, L[24]; var vector At, W, Best; var float Far;
function Tick(float Delta) { if (P == None || !bHold) return; P.SetLocation(Eye - P.EyeHeight * vect(0,0,1)); P.SetRotation(R); P.ViewRotation = R; P.Velocity = vect(0,0,0); }
function Tell(string When)
{
	local Actor A; local string S[40]; local int C[40], J; local string T;
	foreach AllActors(class'Actor', A)
		if (A.IsA('Pawn') || A.IsA('Carcass'))
		{
			T = A.Class.Name $ " " $ A.Mesh $ " " $ A.Skin;
			for (J = 0; J < 39 && S[J] != "" && S[J] != T; J++);
			S[J] = T; C[J]++;
		}
	for (J = 0; J < 40 && S[J] != ""; J++) Log("TRIAL " $ When $ ": " $ C[J] $ " " $ S[J]);
}
auto state Testing
{
Begin:
	Sleep(0.5);
	foreach AllActors(class'PlayerPawn', P) break;
	P.bHidden = true; P.SetCollision(false, false, false); P.bCollideWorld = false; P.GotoState('CheatFlying'); P.ReducedDamageType = 'All'; P.Visibility = 0; P.myHUD.Crosshair = 99; P.myHUD.HudMode = 5; if (P.Weapon != None) P.Weapon.bHideWeapon = true;
	Eye = vect(5700,-7500,-1130); R = rot(-1500,57020,0); GetAxes(R, X, Y, Z); bHold = true; Sleep(3);
	Tell("first");
	if (InStr(Level.GetLocalURL(), "Tour=1") >= 0)
	{
		K = 0; foreach AllActors(class'Carcass', C) if (K < 24) L[K++] = C;
		for (K = 0; K < 24 && L[K] != None; K++)
		{
			C = L[K];
			Far = 0;
			for (I = 0; I < 12; I++) // from where there is room
			{
				W = C.Location + vect(0,0,8); R.Pitch = 5500; R.Yaw = I * 5461; X = vector(R) * 95;
				if (Trace(At, Y, W + X, W, false) == None) At = W + X;
				if (VSize(At - W) > Far + 1) { Far = VSize(At - W); Best = W + (At - W) * 0.92; }
			}
			Eye = Best; R = rotator(C.Location - Best); Sleep(0.7); P.ConsoleCommand("shot"); Log("TRIAL body " $ C $ " " $ C.Mesh $ " " $ C.AnimSequence $ " from " $ Far); Sleep(0.1);
		}
		P.ConsoleCommand("exit"); Sleep(5);
	}
	for (I = 0; I < 6; I++)
	{
		for (K = 0; K < 2; K++) // the left one is shot, the right one torn apart
		{
			N = Spawn(Kind[I],,, Eye + X * 190 + Y * (-60 + 120 * K) + vect(0,0,10), rot(0,1,0) * (R.Yaw + 32768)); if (N == None) { Log("TRIAL no " $ Kind[I]); continue; }
			Sleep(0.05); if (K == 0) Log("TRIAL new " $ N $ " " $ N.Mesh $ " " $ N.Skin); N.Health = 20;
		}
		Sleep(0.6); P.ConsoleCommand("shot"); Sleep(0.1);
		foreach AllActors(class'Pawn', N) if (N.Class == Kind[I] && VSize(N.Location - Eye) < 500) { K++; if (K % 2 == 0) N.TakeDamage(25, P, N.Location, -Y * 3000, 'shot'); else N.TakeDamage(1000, P, N.Location, X * 20000, 'exploded'); }
		Sleep(0.25); P.ConsoleCommand("shot"); Tell("after " $ Kind[I].Name); Sleep(2.5); P.ConsoleCommand("shot"); Sleep(0.2);
	}
	Log("TRIAL life done"); P.ConsoleCommand("exit");
}
defaultproperties
{
	Kind(0)=Class'UnrealShare.LesserBrute'
	Kind(1)=Class'UnrealShare.Nali'
	Kind(2)=Class'UnrealShare.Manta'
	Kind(3)=Class'UnrealShare.NaliRabbit'
	Kind(4)=Class'UnrealShare.Tentacle'
	Kind(5)=Class'UnrealShare.bird1'
}
