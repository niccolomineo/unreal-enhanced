// Takes, carries, puts down and throws one thing of each kind as a player would (?Grab=1; 2: of the game's own; 3: of the bodies), or lets go of every thing at once, to see which have nothing to stand on (?Grab=All)
class TestGrab extends Mutator;
var string S; var transient bool bSame;
var Enhanced E; var PlayerPawn P; var int N, K; var vector Was; var byte bSeen[16]; var Decoration D; var rotator R; var string What; var EnhancedProp C; var Decoration Kind[12]; var int Count;
function string Alive() { local Pawn C; local int A, B, O; foreach AllActors(class'Pawn', C) if (C.Mesh != None && C != P) { if (Left(string(C.Mesh), 14) ~= "EnhancedLife.E") A++; else if (Left(string(C.Mesh), 14) ~= "EnhancedLife.F") B++; else O++; } return A $ " near " $ B $ " far " $ O $ " old"; }
function string Get(string Key) { return Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), Key); }
function Aim(vector At) { R = rotator(At - P.Location - vect(0,0,1) * P.EyeHeight); P.ClientSetRotation(R); P.SetRotation(R); P.ViewRotation = R; }
function bool Near(vector At, float Off) // stands beside it and looks at it
{
	local int I; local vector To, H, M;
	for (I = 0; I < 16; I++)
	{
		To = At + vector(rot(0,4096,0) * I) * Off;
		if (Trace(H, M, To - vect(0,0,200), To + vect(0,0,10), false) == None) continue;
		if (!P.SetLocation(H + vect(0,0,47))) continue;
		if (VSize(P.Location - H - vect(0,0,47)) > 30) continue;
		P.SetPhysics(PHYS_Walking); Aim(At);
		if (FastTrace(At + Normal(P.Location - At) * 12, P.Location + vect(0,0,1) * P.EyeHeight)) return true;
	}
	return false;
}
function Shot() { if (Get("Pics") == "1") P.ConsoleCommand("shot"); }
function int Out() { local EnhancedProp C; local int I; foreach AllActors(class'EnhancedProp', C) I++; return I; }
auto state Testing
{
Begin:
	Sleep(1);
	foreach AllActors(class'Enhanced', E) break;
	foreach AllActors(class'PlayerPawn', P) break;
	P.ReducedDamageType = 'All';
	P.GotoState('PlayerWalking'); P.EyeHeight = P.BaseEyeHeight; // in the Vortex Rikers one wakes up first
	if (Get("Grab") ~= "Dust") // breaks a few of each kind before one's eyes
	for (N = int(Get("From")); N < E.Things && Count < 6; N++)
	{
		K = E.T[N].Of; if (bSeen[K] > 1 || VSize(E.T[N].E) < 15 || !Near(E.T[N].P, 110 + E.T[N].E.X)) continue;
		bSeen[K]++; Count++; Log("TRIAL breaks " $ N $ " of " $ K); Sleep(0.3); E.Harm(N, 1000, E.T[N].P, vector(P.ViewRotation) * 50, 'Exploded', P); Sleep(0.2); Shot(); Sleep(0.6); Shot(); Sleep(0.2);
	}
	if (Get("Grab") ~= "Glass") // breaks screens: two by a shot, two by something thrown; then a glass
	for (N = 0; N < E.Things && Count < 5; N++)
	{
		K = E.T[N].Of; if (K != 6 && (K != 7 || bSeen[7] > 0) || K == 6 && Count > 3 || !Near(E.T[N].P, 70 + VSize(E.T[N].E) * 0.7)) continue;
		if (K == 7) bSeen[7] = 1; Count++; Sleep(0.3); Shot();
		if (K == 7 || Count < 3) E.Harm(N, 20, E.T[N].P, vector(P.ViewRotation) * 500, 'shot', P);
		else
		{
			for (K = 0; K < E.Things; K++) if (E.T[K].Of == 4 && E.T[K].bLight && E.Broken[K] == 0 && VSize(E.T[K].E) < 14) break;
			bSame = E.Broken[K] == 1; C = E.Wake(K); C.SetLocation(P.Location + vect(0,0,1) * P.EyeHeight + vector(P.ViewRotation) * 25); C.PhysicsData.Impulse(vector(P.ViewRotation) * 700 * C.Mass, C.Location);
		}
		Sleep(0.12); Shot(); Sleep(0.6); Shot(); Sleep(0.1); Log("TRIAL glass " $ N $ " of " $ E.T[N].Of $ " at " $ E.T[N].P $ " from " $ P.Location $ " broken " $ E.Broken[N]);
	}
	if (Get("Grab") ~= "Burst") // shoots holes into what is under pressure
	for (N = 0; N < E.Things && Count < 3; N++)
	{
		if (E.T[N].Of != 5 || !Near(E.T[N].P, 110)) continue;
		Count++; Was = E.Now[N]; E.Harm(N, 20, E.T[N].P + Normal(P.Location - E.T[N].P) * 6 + vect(1,2,2), vector(P.ViewRotation) * 500, 'shot', P); E.Harm(N, 20, E.T[N].P + Normal(P.Location - E.T[N].P) * 6 + vect(1,2,2), vector(P.ViewRotation) * 500, 'shot', P);
		for (K = 0; K < 8; K++) { Sleep(0.5); Aim(E.Now[N]); Log("TRIAL burst " $ N $ " after " $ (K + 1) * 0.5 $ " s " $ (E.Now[N] - Was)); if (K < 3) Shot(); }
	}
	if (Get("Grab") ~= "Save") // saves with something in hand and something else in the air, loads that and goes on
	{
		for (N = 0; N < E.Things; N++) if (E.T[N].bLight && E.T[N].E.Z > 9 && Near(E.T[N].P, 55 + E.T[N].E.X)) break;
		Sleep(0.3); P.Grab(); Sleep(0.5); K = 56; E.Wake(K).SetLocation(E.T[K].P + vect(0,0,60)); Log("TRIAL saves holding " $ P.CarriedDecoration $ " " $ N $ " at " $ (E.Now[N] - P.Location));
		bSame = true; Log("TRIAL saving, creatures " $ Alive()); P.ConsoleCommand("SaveGame 9"); Sleep(0.3);
		if (bSame) { P.ClientTravel("?load=9", TRAVEL_Absolute, false); Sleep(40); }
		Sleep(1); Log("TRIAL loaded: holds " $ P.CarriedDecoration $ " at " $ (E.Now[N] - P.Location) $ ", the other fell " $ (E.Now[K] - E.T[K].P) $ ", awake " $ Out() $ ", creatures " $ Alive());
		P.Grab(); Sleep(3); Log("TRIAL put down: " $ (P.CarriedDecoration == None) $ " at " $ (E.Now[N] - P.Location) $ ", awake " $ Out());
		Aim(E.Now[N]); Sleep(0.1); P.Grab(); Sleep(0.5); Log("TRIAL again: " $ P.CarriedDecoration $ " at " $ (E.Now[N] - P.Location));
	}
	if (Get("Grab") ~= "All")
	{
		for (N = 0; N < E.Things; N++) if (E.T[N].bLight) { E.Wake(N); K++; }
		Log("TRIAL let go of " $ K); K = 0;
		Sleep(4); Log("TRIAL after 4 s still moving: " $ Out()); Sleep(4);
		for (N = 0; N < E.Things; N++)
			if (E.T[N].bLight && E.Broken[N] == 0 && VSize(E.Now[N] - E.T[N].P) > 6) { K++; if (K < 40) Log("TRIAL " $ N $ " of " $ E.T[N].Of $ " size " $ E.T[N].E $ " at " $ E.T[N].P $ " went " $ (E.Now[N] - E.T[N].P) $ " turned " $ E.Turn[N]); }
			else if (E.Broken[N] == 1) Log("TRIAL broke " $ N $ " size " $ E.T[N].E);
		Log("TRIAL moved " $ K $ ", still moving " $ Out());
	}
	if (Get("Grab") == "1")
	for (N = 0; N < E.Things; N++)
	{
		if (!E.T[N].bLight) continue;
		K = E.T[N].Of + 4 * int(E.T[N].E.Z < 9); if (bSeen[K] == 1) continue;
		if (!Near(E.Now[N], 55 + E.T[N].E.X)) continue;
		bSeen[K] = 1; What = "thing " $ N $ " of " $ E.T[N].Of $ " size " $ E.T[N].E; Was = E.Now[N];
		Sleep(0.3); P.Grab(); D = P.CarriedDecoration; Log("TRIAL " $ What $ ": holds " $ D $ " from " $ VSize(Was - P.Location) $ ", " $ P.GetStateName() $ " at " $ P.Location $ " looks " $ P.ViewRotation $ " reach " $ E.Reach(P.Location + vect(0,0,1) * P.EyeHeight, vector(P.ViewRotation), E.Now[N], VSize(E.T[N].E) * 0.7));
		if (D == None) continue;
		Sleep(0.7); Log("TRIAL   carried: " $ (P.CarriedDecoration != None) $ ", " $ VSize(E.Now[N] - P.Location) $ " away, went " $ VSize(E.Now[N] - Was));
		R.Yaw += 16384; R.Pitch = -3000; P.ClientSetRotation(R); P.ViewRotation = R;
		Sleep(0.7); Log("TRIAL   turned: " $ (P.CarriedDecoration != None) $ ", " $ (Normal(E.Now[N] - P.Location) dot vector(P.ViewRotation)) $ " ahead");
		Shot(); Sleep(0.1);
		P.Grab(); Sleep(2.5); Log("TRIAL   put down: " $ (P.CarriedDecoration == None) $ ", at " $ (E.Now[N] - Was) $ " turned " $ E.Turn[N] $ " broken " $ E.Broken[N] $ " at rest " $ (Out() == 0));
		if (E.Broken[N] == 1) continue;
		Aim(E.Now[N]); Sleep(0.1); Shot(); Sleep(0.1);
		Aim(E.Now[N]); Sleep(0.2); P.Grab(); Log("TRIAL   again: " $ P.CarriedDecoration); if (P.CarriedDecoration == None) continue;
		Sleep(0.5); R.Pitch = 1500; P.ClientSetRotation(R); P.ViewRotation = R; Sleep(0.4);
		Was = E.Now[N]; P.Fire(); Sleep(2.5); Log("TRIAL   thrown: " $ VSize(E.Now[N] - Was) $ " far, broken " $ E.Broken[N] $ " at rest " $ (Out() == 0));
		if (E.Broken[N] == 0) { Aim(E.Now[N]); Sleep(0.1); E.Harm(N, 1000, E.Now[N], vect(0,0,100), 'shot', P); Log("TRIAL   shot to pieces there"); Sleep(0.35); Shot(); Sleep(0.1); }
	}
	if (Get("Grab") == "2" || Get("Grab") == "3")
	{
		foreach AllActors(class'Decoration', D)
			if (!D.bStatic && !D.bHidden && EnhancedProp(D) == None && (Get("Grab") == "2" && D.bPushable || Get("Grab") == "3" && Carcass(D) != None) && InStr(What, string(D.Class.Name)) < 0 && Count < 12) { What = What $ " " $ D.Class.Name; Kind[Count++] = D; }
		for (N = 0; N < Count; N++)
		{
			D = Kind[N]; if (!Near(D.Location, 50 + D.CollisionRadius)) { Log("TRIAL no way to " $ D); continue; }
			P.Grab(); Log("TRIAL " $ D $ " mass " $ D.Mass $ ": holds " $ P.CarriedDecoration); if (P.CarriedDecoration == None) continue;
			Was = D.Location; R.Yaw += 16384; R.Pitch = 0; P.ClientSetRotation(R); P.ViewRotation = R; Sleep(0.6);
			Log("TRIAL   carried: " $ (P.CarriedDecoration != None) $ ", went " $ VSize(D.Location - Was)); Shot(); Sleep(0.1); P.Grab(); Sleep(1.5); Log("TRIAL   put down " $ (D.Location - Was) $ " " $ D.Physics);
		}
	}
	for (N = 0; N < E.Things; N++) if (E.T[N].bLight && E.Broken[N] == 0 && E.Now[N] != E.T[N].P) S = S $ "," $ N $ ":" $ E.Now[N] $ ":" $ E.Turn[N];
	for (N = 0; N * 180 < Len(S); N++) Log("TRIALEND" $ Mid(S, N * 180, 180));
	Log("TRIAL grab done"); P.ConsoleCommand("exit");
}
