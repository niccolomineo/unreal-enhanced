// Only for our own checks: the ground under things before and after they go (?Of=3,17,...: which), and how those that can be carried look in the open (?To=x,y,z)
class TestShade extends Mutator;
var Enhanced E; var PlayerPawn P; var int N, K; var string List, S; var vector To, H, M, C; var EnhancedProp D;
function string Get(string Key) { return Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), Key); }
function View(vector At, float Off) // from where nothing is in between
{
	local int I; local vector Q;
	for (I = 0; I < 16; I++) { Q = At + vector(rot(5000,4096,0) * 1 + rot(0,4096,0) * I) * Off; if (Trace(H, M, Q, At + vect(0,0,8), false) == None) break; }
	C = Q;
}
function Tick(float Delta)
{
	if (P == None) return;
	if (P.Weapon != None) P.Weapon.bHideWeapon = true; if (P.myHUD != None) { P.myHUD.HudMode = 5; P.myHUD.Crosshair = 99; } P.ProgressTimeOut = 0;
	P.SetLocation(C - vect(0,0,1) * P.EyeHeight); P.ViewRotation = rotator(To - C); P.SetRotation(P.ViewRotation); P.Velocity = vect(0,0,0);
}
auto state Testing
{
Begin:
	Sleep(1);
	foreach AllActors(class'Enhanced', E) break;
	foreach AllActors(class'PlayerPawn', P) break;
	P.bHidden = true; P.SetCollision(false, false, false); P.bCollideWorld = false; P.GotoState('CheatFlying'); P.ReducedDamageType = 'All';
	List = Get("Of");
	if (List == "") for (N = 0; N < ArrayCount(E.T); N++) if (E.T[N].Under != "") Log("TRIAL thing " $ N $ " of " $ E.T[N].Of $ " light " $ E.T[N].bLight $ " at " $ E.T[N].P $ " size " $ E.T[N].E);
	while (List != "")
	{
		N = int(List); K = InStr(List, ","); if (K < 0) List = ""; else List = Mid(List, K + 1);
		To = E.T[N].P; View(To, FMax(VSize(E.T[N].E) * 1.6, 110)); Sleep(2); P.ConsoleCommand("shot"); Sleep(0.3);
		if (E.T[N].bLight)
		{
			D = E.Wake(N); S = Get("To"); if (S == "") D.SetLocation(To + Normal((C - To) * vect(1,1,0)) * 45 + vect(0,0,6)); else { H.X = float(S); S = Mid(S, InStr(S, ",") + 1); H.Y = float(S); H.Z = float(Mid(S, InStr(S, ",") + 1)); D.SetLocation(H); }
			Sleep(2.5); if (Get("To") != "") { To = E.Now[N]; View(To, 110); Sleep(1.5); }
			Log("TRIAL moved " $ N $ " to " $ E.Now[N] $ " lit " $ E.Light(E.T[N].P, H) $ H $ " and now " $ E.Light(E.Now[N], M) $ M);
		}
		else { E.Harm(N, 1000, To, vector(P.ViewRotation) * 50, 'Exploded', P); Log("TRIAL broke " $ N); Sleep(5); }
		P.ConsoleCommand("shot"); Sleep(0.3);
	}
	P.ConsoleCommand("exit");
}
