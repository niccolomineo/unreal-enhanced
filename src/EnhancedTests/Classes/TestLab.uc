// Trial of light and physics: ?Light=0/1 (1 = one that casts shadows), ?Drop=number of barrels. Follows the views of TestViews
class TestLab extends Mutator;
var int Kind, Drop, Last, Ticks;
var LabLight L;
var TestViews V;
var bool bReady; var Enhanced E;
var Nali Guest;
function int Get(string K) { return int(Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), K)); }
function PostBeginPlay()
{
	Super.PostBeginPlay();
	if (Get("Who") == 0) return;
	class'GameInfo'.Default.bCastShadow = true; class'GameInfo'.Default.bDecoShadows = true; class'GameInfo'.Default.bUseRealtimeShadow = true; class'GameInfo'.Default.bCastProjectorShadows = true;
}
function Stand(vector At, int Yaw, int Who)
{
	local Nali N; local Mesh Shape; local rotator R; local vector On, Out;
	R.Yaw = Yaw; N = Spawn(class'Nali',,, At, R);
	if (N == None) { Log("TRIAL nobody can stand at " $ At); return; }
	if (Who == 1) { Shape = class'FemaleOne'.Default.Mesh; N.Mesh = Shape; N.Skin = class'FemaleOne'.Default.Skin; N.DrawScale = class'FemaleOne'.Default.DrawScale; N.PrePivot = class'FemaleOne'.Default.PrePivot; N.SetCollisionSize(17, 39); }
	if (N.Trace(On, Out, At - vect(0,0,300), At, false) != None) N.SetLocation(On + vect(0,0,1) * N.CollisionHeight);
	N.GotoState(''); N.SetPhysics(PHYS_None); N.LoopAnim(N.AnimSequence, 0.01); if (Who == 1) N.LoopAnim('Breath1', 0.3); else N.LoopAnim('Breath', 0.3);
	Log("TRIAL stands " $ N $ " at " $ N.Location);
}
function Tick(float Delta)
{
	local Mover W; local EnhancedSparks K; local Actor M; local GlowMesh G; local int I, N; local Actor B; local vector P; local string S; local Mesh Shape; local Pawn Nobody; local SolidMesh H; local vector Way;
	if (V == None) { foreach AllActors(class'TestViews', V) break; return; }
	if (V.Count == 0) return;
	if (E == None) foreach AllActors(class'Enhanced', E) break;
	if (!bReady)
	{
		bReady = true; foreach AllActors(class'Enhanced', E) { E.bLean = Get("Lean") == 1; E.bAll = Get("All") == 1; E.Test = Get("Test"); if (Get("Weak") != 0) E.Weak = Get("Weak"); E.Here = -1; if (Get("Only") > 0) for (I = 0; I < E.Models; I++) if ((E.Piece[I].Sprite == None || InStr(string(E.Piece[I].Sprite.Name), "_") > 0) != (Get("Only") == 2)) E.Away[I] = 1; } if (Get("Who") == 1) { Guest = Spawn(class'Nali',,, vect(5905,-7480,-1170), rot(0,16384,0)); Log("TRIAL guest " $ Guest $ " shadow " $ Guest.Shadow); } Kind = Get("Light"); Drop = Get("Drop");
		S = Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), "Mesh"); // ?Copies=n?Mesh=name: so many copies of one model on the grass of the upper village, to see what many small things cost
		if (S != "") { Shape = Mesh(DynamicLoadObject("EnhancedArt." $ S, class'Mesh')); N = Sqrt(Get("Copies")); for (I = 0; I < N * N; I++) { H = Spawn(class'SolidMesh',,, vect(5300,-8300,-1215) + vect(1,0,0) * (1000.0 / N * (I % N)) + vect(0,1,0) * (1000.0 / N * (I / N))); H.Mesh = Shape; H.SetCollision(false, false, false); H.bUnlit = true; H.ScaleGlow = 2; H.bHidden = false; } Log("TRIAL copies " $ N * N $ " of " $ Shape); }
		S = Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), "Stand"); // ?Stand=x,y,z,yaw,who_...: somebody who stands there, to see how big things are (1 = somebody like the player, 0 = a Nali)
		while (S != "") { P.X = V.Cut(S, ","); P.Y = V.Cut(S, ","); P.Z = V.Cut(S, ","); I = int(V.Cut(S, ",")); N = int(V.Cut(S, "_")); Stand(P, I, N); }
		if (Get("Bare") == 1) foreach AllActors(class'Actor', M) if (M.IsA('EnhancedSpray')) M.bHidden = true;
		if (Get("Bare") == 1) foreach AllActors(class'Actor', M) if (M.Mesh != None && (Left(M.Mesh.Name, 5) == "Plant" || Left(M.Mesh.Name, 4) == "Fall" || (Left(M.Mesh.Name, 4) == "Leaf" || Left(M.Mesh.Name, 4) == "Card") || Left(M.Mesh.Name, 5) == "Grass")) M.DrawType = DT_None;
		if (Get("Solid") == 1)
		{
			foreach AllActors(class'Actor', M)
				if (M.IsA('EnhancedMesh') && (Left(M.Mesh.Name, 5) == "Plant" || (Left(M.Mesh.Name, 4) == "Leaf" || Left(M.Mesh.Name, 4) == "Card")) && VSize(M.Location - vect(5930,-7670,-1150)) < 700)
				{
					H = Spawn(class'SolidMesh',,, M.Location, rot(0,0,0)); Shape = M.Mesh; H.Mesh = Shape; H.SetCollision(false, false, false); H.SetCollision(true, true, true); N++;
				}
			B = Trace(P, Way, vect(5930,-7900,-1150), vect(5930,-7350,-1150), true); Log("TRIAL solid " $ N $ ": a shot stops at " $ P $ " on " $ B);
			B = Trace(P, Way, vect(5930,-7900,-1180), vect(5930,-7350,-1180), true, vect(17,17,39)); Log("TRIAL solid: someone walking stops at " $ P $ " on " $ B);
			N = 0;
		}
		if (Kind == 7) { P = vect(5760,-7540,-1110); S = Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), "Lamp"); if (S != "") { P.X = V.Cut(S, ","); P.Y = V.Cut(S, ","); P.Z = V.Cut(S, ","); } L = Spawn(class'LabLight',,, P); L.bSpecialLit = false; L.LightRadius = 22; L.LightHue = 20; L.LightSaturation = 90; E.Watch(L); } // a lamp as the game has them: the mod must see to the rest
		else if (Kind == 8) { L = Spawn(class'LabLight',,, vect(5760,-7540,-1110)); L.bSpecialLit = false; L.LightRadius = 16; E.Watch(L); }
		else if (Kind >= 0)
		{
			foreach AllActors(class'Actor', M)
				if (M.IsA('EnhancedMesh') && Left(M.Mesh.Name, 5) != "Grass" && VSize(M.Location - vect(5600,-8000,-1150)) < 2200)
				{
					G = Spawn(class'GlowMesh',,, M.Location, rot(0,0,0));
					Shape = M.Mesh; G.Mesh = Shape; N++;
					if (Kind >= 2 && Kind < 6) M.bHidden = true; // what the lamp gives, alone
				}
			L = Spawn(class'LabLight',,, vect(5500,-7800,-1130));
			if (Kind == 3) L.LightType = LT_None;
			if (Kind == 1 || Kind == 4) L.LightEffect = LE_OmniBumpMap;
			Log("TRIAL lab: " $ N $ " lit twice, lamp " $ L $ "" $ L.LightEffect);
		}
	}
	if (L != None && Kind < 7) foreach AllActors(class'GlowMesh', G) G.bHidden = VSize(G.Location - L.Location) > L.LightRadius * 25 + 350; // ponytail: by the distance of their middles
	Ticks++;
	if (Guest != None && Ticks % 150 == 0) { Log("TRIAL shadow " $ Guest.Shadow $ " at " $ Guest.Shadow.Location $ " attached " $ Projector(Guest.Shadow).bHasAttached $ " scale " $ Projector(Guest.Shadow).ProjectorScale $ " who at " $ Guest.Location $ " seen " $ Level.TimeSeconds - Guest.LastRenderedTime $ " on " $ Projector(Guest.Shadow).DecalActors[0]); }
	if (Get("Walk") > 0 && V.Count == 4 && Ticks % 10 == 0) Log("TRIAL walks at " $ V.P.Location $ " zone " $ V.P.Region.ZoneNumber);
	if (Get("Sparks") > 0 && Ticks % Get("Sparks") == 0) { S = Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), "Lamp"); P.X = V.Cut(S, ","); P.Y = V.Cut(S, ","); P.Z = V.Cut(S, ","); K = Spawn(class'EnhancedSparks',,, P); K.Fly(); E.Watch(K); } // a short circuit every so many pictures
	if (Get("Open") > 0 && Ticks == Get("Open")) foreach AllActors(class'Mover', W) { W.Trigger(self, V.P); W.DoOpen(); } // every door and lift
	if (Kind == 7 && Ticks == 200) { N = 0; for (I = 0; I < 32; I++) if (!E.Glow[I].bHidden) { N++; if (N < 6) Log("TRIAL glow " $ E.Glow[I].Mesh $ " " $ E.Glow[I].Style); } Log("TRIAL first " $ E.Shining[0] $ " " $ E.Shining[1] $ " me " $ E.Me $ " " $ E.Last $ " type " $ L.LightType $ " " $ L.LightBrightness $ " at " $ L.Location); Log("TRIAL lamp " $ L $ " " $ E.Lamp[0].Of $ " reach " $ E.Lamp[0].Reach() $ " glows " $ N); }
	if (V.Count != Last)
	{
		Last = V.Count;
		if (Get("Pairs") == 1) { Level.Game.SetGameSpeed(0.1); E.bAll = Last % 2 == 0; E.Here = -1; } // each place twice: once with everything, and hardly any time for the clouds to move
		if (Get("Walk") > 0 && Last == 4)
		{
			I = Get("Walk") - 1;
			V.P.bCollideWorld = true; V.P.SetLocation(E.H[I].P + E.H[I].Out * (E.H[I].Deep + 21) + vect(0,0,46));
			V.P.Acceleration = E.H[I].Out * -100; Log("TRIAL walks from " $ V.P.Location); E.Pass(0.01);
		}
		if (Get("Open") == 1 && Last == 2) for (I = 0; I < E.Holes; I++) E.Harm(E.H[I].T - 1, 1000, E.H[I].P + vect(0,0,45), E.H[I].Out * 1000, 'Exploded', V.P); // all the walls that can break
		if (Get("Hit") > 0 && Last == 2)
		{
			P = V.P.Location + V.P.EyeHeight * vect(0,0,1);
			B = V.P.Trace(Way, P, P + vector(V.Aim) * 3000, P, true);
			Log("TRIAL hits " $ B $ " at " $ Way $ " from " $ P $ " " $ VSize(Way - P));
			if (B != None) B.TakeDamage(Get("Hit"), V.P, Way, vector(V.Aim) * 30000, 'shot');
		}
		if (Get("Blast") > 0 && Last == 2)
		{
			P = V.P.Location + V.P.EyeHeight * vect(0,0,1);
			B = V.P.Trace(Way, P, P + vector(V.Aim) * 3000, P, true);
			Log("TRIAL blast near " $ B $ " at " $ Way);
			V.P.HurtRadius(Get("Blast"), 220, 'Exploded', 40000, Way - vector(V.Aim) * 8);
		}
		if (L != None) switch (Last) { case 1: P = vect(5740,-7560,-1060); break; case 2: P = vect(6130,-7560,-1060); break; case 3: P = vect(5930,-7860,-1080); break; default: P = vect(5930,-7500,-1020); }
		if (L != None) L.SetLocation(P);
		if (Kind == 8) { if (Last == 3) P = vect(6040,-7540,-1200); else if (Last == 4) P = vect(5650,-7420,-1215); else P = vect(0,0,0); L.SetLocation(P); } // a barrel, a fence
		if (Kind == 7 && Level.Outer.Name != 'NyLeve') { S = Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), "Lamp"); P.X = V.Cut(S, ","); P.Y = V.Cut(S, ","); P.Z = V.Cut(S, ","); L.SetLocation(P); }
		else if (Kind == 7) { if (Last == 2) L.LightType = LT_None; else L.LightType = LT_Steady; if (Last == 4) L.SetLocation(vect(5990,-7420,-1150)); else L.SetLocation(vect(5840,-7440,-1140)); }
		if (Kind == 6) // 1 no lamp, 2 on the left, 3 on the right, 4 its light alone, 5 that with shadows, 6 as 3 with what was there dark
		{
			if (Last == 3) P = vect(6120,-7600,-1110); else P = vect(5760,-7540,-1110);
			L.SetLocation(P); L.LightHue = 18; L.LightSaturation = 40; L.LightRadius = 20;
			if (Last == 1) L.LightType = LT_None; else L.LightType = LT_Steady;
			if (Last == 5) L.LightEffect = LE_OmniBumpMap;
			if (Last == 4) foreach AllActors(class'Actor', M) if (M.IsA('EnhancedMesh')) M.bHidden = true;
		}
		if (Kind == 5) // which lights reach which models: 1 lamp and models special, 2 the same without lamp, 3 only the models, 4 neither, 5 neither and no lamp, 6 as 4 with a larger one
		{
			L.SetLocation(vect(5740,-7560,-1060));
			L.bSpecialLit = Last < 3;
			if (Last == 2 || Last == 5) L.LightType = LT_None; else L.LightType = LT_Steady;
			if (Last == 6) L.LightRadius = 80;
			foreach AllActors(class'GlowMesh', G) G.bSpecialLit = Last < 4;
		}
		if (Last == 1) for (I = 0; I < Drop; I++) Spawn(class'Prop_Barrel',,, vect(5870,-7670,-980) + vect(1,0,0) * (50 * (I % 3)) + vect(0,0,1) * (62 * (I / 3)) + vect(0,7,0) * (I % 2));
		if (Last == 2) foreach AllActors(class'Actor', B) if (B.IsA('Prop_Barrel')) B.TakeDamage(5, Nobody, B.Location - vect(0,0,10), vect(0,0,1) * 2000, 'Exploded');
	}
	if (Ticks % 50 == 0 && Drop > 0) { foreach AllActors(class'Actor', B) if (B.IsA('Prop_Barrel')) { S = S $ " " $ int(B.Location.X) $ "/" $ int(B.Location.Y) $ "/" $ int(B.Location.Z); } Log("TRIAL barrels" $ S); }
}
