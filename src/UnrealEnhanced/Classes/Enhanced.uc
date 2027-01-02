// What the mod does to a level: shows its own models in place of the old surfaces, throws shadows, lets things break and be carried. Started as a mutator it hands over to the one that knows the level; where there is none, all stays as it is
class Enhanced extends Mutator;
struct ThingIs { var int Of; var float Health; var int Hole; var vector P, E; var int First, Count; var bool bLight; var string Under; var vector U; }; // Of: 0 wood, 1 clay, 2 staves, 3 stone, 4 metal, 5 the same with something in it that is under pressure: these two do not break. 6 a screen, 7 glass: only EnhancedRikers has these. First, Count: of Q. bLight: one can carry it. Under, U: what makes the ground as light as it is without it
struct PartIs { var string N; var vector P; var rotator R; var vector H; var bool bRooted, bWood; };
struct BoleIs { var vector P; var float R, H; var int T; }; // trees, posts, round huts: one cannot walk through them
struct BlockIs { var vector P, E; var int Yaw, T; }; // solid with flat sides: floors, steps, rails. E: half its size
struct HingeIs { var int T, On; var vector P, X; var float Far; }; // what opens: turns around X in P by so much. On: what it hangs on, 0 = nothing that breaks
struct HoleIs { var vector P, Out; var float Half, Tall, Deep; var int T; }; // where a wall can give way: from its inner face on the floor outwards
struct FireIs { var int Kind; var vector P; }; // as in EnhancedFire
struct LitIs { var vector P; var int X, Y, Z, First; }; // cubes of 64, three letters each, for red, green and blue: how light it is there. First: of Row, one for each line along X
struct Place { var string N; var vector P; var int T; var vector G, Lo, Hi; }; // T: which thing it is part of, counted from 1. G: how much of its picture's red, green and blue it shows where it stands; none = all. Lo, Hi: how far it reaches; the engine's own answer counts specks in the air
struct Which { var string From; var name N; }; // package and name: other packages have textures of the same name
// What a level has of all that: written by mod.py for NyLeve's Falls, by vortex.py for the Vortex Rikers
var string Art; // the package its models are in
var array<Place> A; var int Models;
var array<ThingIs> T; var int Things;
var array<PartIs> Q;
var array<BoleIs> B;
var array<HoleIs> H; var int Holes;
var array<BlockIs> Slab;
var array<HingeIs> Hinge;
var array<FireIs> Fire;
var array<LitIs> Lit; var array<string> Row;
var array<int> Inner; // of A: only to be seen from near
var array<string> Seen, Column; var vector Corner; var int Cube, Wide, High; // what is in sight from each cube of the level
var array<Which> Hide, Deep; // textures of the game that our models stand in for, and those that they use
var int Twice; // the first so many of Deep are their own macro texture, the others get our grain
var vector Sun; // where it is
var array<vector> Crown; var int Crowns; // of the trees one can walk up to
// As the game goes on
var array<EnhancedMesh> Piece;
var array<BoundingBox> Box;
var array<byte> Away;      // 1 = broken, or a gap in a wall that still stands: never shown. 2 = moves about: always shown
var array<float> Health;
var array<byte> Broken, Bare; // Bare: the ground under it has been made lighter
var array<vector> Now; var array<rotator> Turn; // where it is, and how it lies
var transient array<Texture> Hidden, Deeper, Detail, Macro; // found in the game, and what those had before
var float Wait;
var int Weak;
var bool bAll;              // and all is in sight
var int Test;               // and what to leave out, to see what it costs
var bool bLean;             // only for our own checks: the sun gets everywhere
var int Here;               // the cube the player looks from
var PlayerPawn Me;
var transient bool bOn;     // not in a saved game: once that is loaded the textures must change again
var transient Actor Shining[64]; var transient int Last; // what came into the level of late and may give light
var transient EnhancedLamp Lamp[3];
var transient EnhancedGlow Glow[32];
var transient EnhancedShadow Cast[6]; // two for each lamp
var transient float Again, Stamp;
var transient EnhancedShadow Laid[2]; // of things that do not stand any more where they did
var transient bool bBurns;
var transient Mesh Close[16], Distant[16]; // of each creature
var transient Actor Fresh[64]; var transient int News; // creatures that came into the level just now
var array<Mover> Ride; var array<int> Rides; var int Riders; // doors and lifts, and the models that go with them
var EnhancedSound Ears;
var int Green[1200], Greens; // of Piece: leaves and grass
var transient EnhancedPeek Peek; // what shows what is behind such a hole
var Texture Film; var transient EnhancedFilm Lens; // what is laid over the finished picture
var EnhancedPane Pane[32]; // two for each such hole

function PostBeginPlay()
{
	local EnhancedMesh M; local Actor O; local int I, N; local Mover W; local EnhancedSlab S; local EnhancedHinge Q; local EnhancedGrab G;
	Super.PostBeginPlay();
	if (Class == class'Enhanced') { switch (Level.Outer.Name) { case 'NyLeve': Spawn(class'EnhancedNyLeve'); break; case 'Vortex2': Spawn(class'EnhancedRikers'); break; } Destroy(); return; }
	Models = Array_Size(A); Things = Array_Size(T); Holes = Array_Size(H); Crowns = Array_Size(Crown);
	Array_Size(Piece, Models); Array_Size(Box, Models); Array_Size(Away, Models); Array_Size(Health, Things); Array_Size(Broken, Things); Array_Size(Bare, Things); Array_Size(Now, Things); Array_Size(Turn, Things);
	for (I = 0; I < Models; I++)
	{
		M = Spawn(class'EnhancedMesh',,, A[I].P, rot(0,0,0));
		M.Mesh = Mesh(DynamicLoadObject(Art $ "." $ A[I].N $ "a", class'Mesh'));
		if (Left(A[I].N, 5) != "Grass" && Left(A[I].N, 4) != "Leaf" && Left(A[I].N, 4) != "Card") M.Sprite = Texture(DynamicLoadObject(Art $ ".L" $ A[I].N, class'Texture', true));
		if (M.Mesh == None) Log("ENHANCED missing " $ A[I].N);
		M.Mod = self; M.Thing = A[I].T; M.Which = I;
		if (Left(A[I].N, 5) == "Shade") { M.Style = STY_Modulated; M.ScaleGlow = 1; }
		M.VisibilityRadius = Far(I); if (A[I].G.X > 0) M.Shine(A[I].G);
		if ((Left(A[I].N, 4) == "Card" || Left(A[I].N, 4) == "Gras") && Greens < ArrayCount(Green)) Green[Greens++] = I;
		if (M.Thing > 0) M.Harden();
		if (Left(A[I].N, 3) == "Gap") { Away[I] = 1; M.bHidden = true; }
		Piece[I] = M; Box[I].Min = A[I].Lo; Box[I].Max = A[I].Hi; if (A[I].Lo == A[I].Hi) Box[I] = M.GetBoundingBox(true);
	}
	foreach AllActors(class'Mover', W)
		for (I = 0; I < Models; I++)
			if (Left(A[I].N, 5) == "Mover" && (A[I].N ~= string(W.Name) || Left(A[I].N, Len(string(W.Name)) + 1) ~= (W.Name $ "Z"))) { W.bHidden = true; Away[I] = 2; Ride[Riders] = W; Rides[Riders++] = I; }
	for (I = 0; I < Things; I++) { Health[I] = T[I].Health; Now[I] = T[I].P; }
	G = Spawn(class'EnhancedGrab'); G.Mod = self; G.AddSelfToGame();
	for (I = 0; I < Holes * 2; I++) // walls are felt on both sides
	{
		M = Spawn(class'EnhancedMesh',,, H[I / 2].P + H[I / 2].Out * (-6 + (I % 2) * (H[I / 2].Deep + 12)) + vect(0,0,45), rot(0,0,0));
		M.DrawType = DT_None; M.Mod = self; M.Thing = H[I / 2].T; M.SetCollisionSize(12, 45); M.bProjTarget = true; M.bBlockZeroExtentTraces = false; M.SetCollision(true, false, false); // explosions only hurt targets; shots must pass it and hit the wall itself
	}
	for (I = 0; I < Array_Size(B); I++)
		if (B[I].T == 0) { O = Spawn(class'EnhancedPost',,, B[I].P + vect(0,0,0.5) * B[I].H, rot(0,0,0)); O.SetCollisionSize(B[I].R, B[I].H * 0.5); } // those of things that break have their own
	for (I = 0; I < Array_Size(Slab); I++) { S = Spawn(class'EnhancedSlab',,, Slab[I].P, rot(0,1,0) * Slab[I].Yaw); S.Fit(Slab[I].E); }
	for (I = 0; I < Array_Size(Hinge); I++) { Q = Spawn(class'EnhancedHinge'); Q.Set(self, I); if (Q.bLid) Q.Chest = N++; }
	Clear();
	Ears = Spawn(class'EnhancedSound'); Ears.Mod = self;
	Begin();
	Ears.Start();
	Dress();
}
function Begin(); // what only this level has
function Stir(float Delta); // the same, every moment
function Sighted(); // the same, when something else is in sight
function Knock(vector At, float Force, Pawn By); // something thrown hit what is there
function float Far(int I) // from where on nobody would notice it
{
	local string S; S = Left(A[I].N, 4);
	if (S == "Gras") return 3000;
	if (S == "Leaf") return 4000;
	if (S == "Plan" && VSize(A[I].Hi - A[I].Lo) < 400) return 4000;
	return 0;
}
// A trunk in the way of those who follow the level's own paths would hold them up: one can walk through it
function Clear()
{
	local NavigationPoint F; local EnhancedPost X; local Actor A, B; local int I, Flags, Far; local vector At, Way, P, Q;
	foreach AllActors(class'NavigationPoint', F)
		for (I = 0; I < 16; I++)
		{
			if (F.Paths[I] < 0) continue;
			F.describeSpec(F.Paths[I], A, B, Flags, Far);
			if (A == None || B == None) continue;
			P = A.Location; Q = B.Location;
			foreach TraceActors(class'EnhancedPost', X, At, Way, Q, P, vect(17,17,20)) X.SetCollision(false, false, false);
		}
}
function Tick(float Delta)
{
	local int I;
	if (!bOn) { Dress(); Here = -1; }
	if (Me == None || Me.bDeleteMe) { foreach AllActors(class'PlayerPawn', Me) break; if (Me == None) return; }
	if (Lens == None && Me.myHUD != None) { Lens = EnhancedFilm(Me.myHUD.AddOverlay(class'EnhancedFilm', true)); Lens.Mod = self; }
	Follow();
	Look();
	Wait -= Delta;
	if (Wait <= 0) { Wait = 0.5; Shade(); Ground(); Apart(); Lighten(); }
	Stamp -= Delta; if (Stamp <= 0) { Stamp = 0.1; Trample(); }
	if (!bBurns) Burn();
	Pass(Delta);
	Shine(Delta);
	for (I = 0; I < News; I++) Flesh(Fresh[I]);
	News = 0;
	Stir(Delta);
}

function Follow()
{
	local int I; local EnhancedMesh M;
	for (I = 0; I < Riders; I++)
	{
		M = Piece[Rides[I]];
		if (M.Location == Ride[I].Location && M.Rotation == Ride[I].Rotation) continue;
		M.SetLocation(Ride[I].Location); M.SetRotation(Ride[I].Rotation);
		Box[Rides[I]] = M.GetBoundingBox(true);
	}
}

// ---- what is in sight

function int Digit(string S, int I) { return Asc(Mid(S, I, 1)) - 48; }
function int SetAt(vector P) // which of Seen; 0 = not known
{
	local int X, Y, Z; local string S;
	P = (P - Corner) / Cube;
	X = int(P.X); Y = int(P.Y); Z = int(P.Z);
	if (X < 0 || X >= Wide || Y < 0 || Z < 0 || Z >= High || X + Y * Wide >= Array_Size(Column)) return 0;
	S = Column[X + Y * Wide];
	return Digit(S, Z * 3) + Digit(S, Z * 3 + 1) * 32 + Digit(S, Z * 3 + 2) * 1024;
}
// The engine draws all that lies ahead, also behind a hill: only what can be seen from here is left to it
function Look()
{
	local vector E; local int N, I, K, M, Sets, Bits; local string S[5]; local bool bHide, bKnown;
	if (Me.ViewTarget != None) E = Me.ViewTarget.Location; else E = Me.Location + vect(0,0,1) * Me.EyeHeight;
	N = SetAt(E); bKnown = N > 0 && !bAll;
	if (N == Here || N == 0 && Here > 0 && !bAll) return; // not known: as it was a moment ago
	Here = N;
	S[0] = Seen[N]; Sets = 1;
	for (I = 0; I < Holes && Sets < 5; I++) // through a hole in a wall one sees what is seen from both its sides
		if (Broken[H[I].T - 1] == 1 && VSize(E - H[I].P) < 1500)
		{
			N = SetAt(H[I].P + H[I].Out * -60 + vect(0,0,60)); if (N > 0) S[Sets++] = Seen[N];
			N = SetAt(H[I].P + H[I].Out * (H[I].Deep + 60) + vect(0,0,60)); if (N > 0) S[Sets++] = Seen[N];
		}
	for (I = 0; I < Models; I++)
	{
		if (I % 5 == 0) { if (!bKnown) Bits = 31; else { Bits = 0; for (M = 0; M < Sets; M++) Bits = Bits | Digit(S[M], K); } K++; }
		bHide = (Bits & (1 << (I % 5))) == 0 && Away[I] != 2 || Away[I] == 1 || Away[I] == 3;
		if (Piece[I].bHidden != bHide) Piece[I].bHidden = bHide;
	}
	Sighted();
}

// What is in a hut can only be seen from near, through its door: farther away nobody draws it
function Apart()
{
	local int I, N; local float Far;
	for (N = 0; N < Array_Size(Inner); N++)
	{
		I = Inner[N]; if (Away[I] == 1) continue;
		Far = VSize((Box[I].Min + Box[I].Max) * 0.5 - Me.Location);
		if (Away[I] == 0 && Far > 1100) { Away[I] = 3; Here = -1; }
		else if (Away[I] == 3 && Far < 1000) { Away[I] = 0; Here = -1; }
	}
}

// ---- shadows

// The four that show most get a shadow that falls on our ground. Each costs about two thousandths of a second, so not everyone
function Shade()
{
	local Pawn P, Is[4]; local EnhancedShadow S; local int K, N; local float D, Best[4];
	foreach RadiusActors(class'Pawn', P, 1100, Me.Location)
	{
		if (P.bNoDynamicShadowCast || P.bHidden || P.Mesh == None) continue;
		if (EnhancedShadow(P.Shadow) == None)
		{
			if (P.Shadow != None) P.Shadow.Destroy();
			S = Spawn(class'EnhancedShadow', P); S.Mod = self; P.Shadow = S;
		}
		EnhancedShadow(P.Shadow).bOff = true;
		if (P != Me && Level.TimeSeconds - P.LastRenderedTime > 1) continue;
		D = (P.CollisionRadius + 10) / (VSize(P.Location - Me.Location) + 60);
		for (K = 0; K < 4; K++)
			if (D > Best[K])
			{
				for (N = 3; N > K; N--) { Best[N] = Best[N - 1]; Is[N] = Is[N - 1]; }
				Best[K] = D; Is[K] = P;
				break;
			}
	}
	for (K = 0; K < 4; K++) if (Is[K] != None) EnhancedShadow(Is[K].Shadow).bOff = false;
}
// So do the two things that lie nearest, of those that were moved: what the others throw is part of the light on the ground
function Ground()
{
	local int I, K; local int Is[2]; local float D, Best[2]; local EnhancedShadow S; local EnhancedMesh M;
	Best[0] = 600; Best[1] = 600;
	for (I = 0; I < Things; I++)
	{
		if (!T[I].bLight || Broken[I] == 1 || Bare[I] == 0) continue;
		D = VSize(Now[I] - Me.Location) / FMax(VSize(T[I].E), 8) * 16;
		if (D < Best[0]) { Best[1] = Best[0]; Is[1] = Is[0]; Best[0] = D; Is[0] = I + 1; } else if (D < Best[1]) { Best[1] = D; Is[1] = I + 1; }
	}
	if (Laid[0] != None && Laid[1] != None && EnhancedMesh(Laid[1].Owner).Thing == Is[0]) { S = Laid[0]; Laid[0] = Laid[1]; Laid[1] = S; }
	for (K = 0; K < 2; K++)
	{
		S = Laid[K];
		if (S != None && !S.bDeleteMe && Is[K] > 0 && EnhancedMesh(S.Owner).Thing == Is[K]) continue;
		if (S != None) S.Destroy();
		if (Is[K] == 0) continue;
		M = None_();
		for (I = 0; I < Models && M == None; I++) if (A[I].T == Is[K] && Piece[I].Sprite != None) M = Piece[I];
		if (M == None) continue;
		S = Spawn(class'EnhancedShadow', M); S.Mod = self; S.Size = VSize(T[Is[K] - 1].E) * 2.2; Laid[K] = S;
	}
}
function EnhancedMesh None_() { local EnhancedMesh M; return M; }
// Its shadow goes with it: the ground gets as light as it is without
function Uncover(int I)
{
	local int K; local EnhancedMesh M; local Mesh Shape;
	if (Bare[I] == 1) return;
	Bare[I] = 1;
	if (T[I].Under == "") return;
	for (K = 0; K < Models; K++) if (A[K].N == T[I].Under) { Away[K] = 1; Piece[K].bHidden = true; return; }
	Shape = Mesh(DynamicLoadObject(Art $ "." $ T[I].Under $ "a", class'Mesh'));
	for (K = 0; K < 2; K++) { M = Spawn(class'EnhancedMesh',,, T[I].U, rot(0,0,0)); M.Mesh = Shape; M.Style = STY_Modulated; M.ScaleGlow = 1; M.Mod = self; M.VisibilityRadius = 1400; }
}
// How light it is there, in twelfths of a doubling for red, green and blue
function bool Light(vector P, out vector L)
{
	local int I, K, N; local vector D; local string S;
	for (I = 0; I < Array_Size(Lit); I++)
	{
		D = (P - Lit[I].P) / 64;
		if (D.X < 0 || D.Y < 0 || D.Z < 0 || D.X >= Lit[I].X || D.Y >= Lit[I].Y) continue;
		for (K = 0; K < 2 && D.Z < Lit[I].Z; K++) { S = Row[Lit[I].First + int(D.Y) + int(D.Z) * Lit[I].Y]; N = int(D.X) * 3; L.X = Digit(S, N); L.Y = Digit(S, N + 1); L.Z = Digit(S, N + 2); if (L.X > 0) return true; D.Z += 1; } // the middle of the first may be in the ground
	}
	return false;
}
// Which way the light goes there: from the sun where that gets to, else straight down
function vector LightAt(Actor A)
{
	local vector At, N;
	if (bLean || !A.Region.Zone.bWaterZone && Trace(At, N, A.Location + Sun * 2500, A.Location, false) == None) return -Sun;
	return vect(0.05,0,-1);
}
// The pieces that something so large touches on its way from a place to another, those of plants left out
function int Around(vector P, vector Q, float R, out EnhancedMesh Near[16])
{
	local int I, N; local vector Low, High;
	Low.X = FMin(P.X, Q.X) - R; Low.Y = FMin(P.Y, Q.Y) - R; Low.Z = FMin(P.Z, Q.Z) - R; High.X = FMax(P.X, Q.X) + R; High.Y = FMax(P.Y, Q.Y) + R; High.Z = FMax(P.Z, Q.Z) + R;
	for (I = 0; I < Models && N < 16; I++)
		if (Box[I].Max.X > Low.X && Box[I].Min.X < High.X && Box[I].Max.Y > Low.Y && Box[I].Min.Y < High.Y && Box[I].Max.Z > Low.Z && Box[I].Min.Z < High.Z && Away[I] != 1 && Piece[I].Sprite != None && (A[I].T > 0 || Left(A[I].N, 5) != "Plant"))
			Near[N++] = Piece[I];
	return N;
}

// ---- creatures and bodies

// It gets the finer model and skin of the same name, if there are any. The movements have the same names too
function Flesh(Actor A)
{
	local Mesh Shape; local int I; local string S;
	if (A == None || A.bDeleteMe || A.Mesh == None) return;
	S = string(A.Mesh.Name);
	if (Left(string(A.Mesh), 13) ~= "EnhancedLife.") S = Mid(S, 1); else if (!(Left(string(A.Mesh), 12) ~= "UnrealShare.")) return; // the first: in a saved game, or what is left of one that had it
	Shape = Mesh(DynamicLoadObject("EnhancedLife.E" $ S, class'Mesh', true));
	if (Shape == None) return;
	A.Mesh = Shape;
	if (A.AmbientGlow < 20) A.AmbientGlow = 20; // the side away from the lamps was pitch black, which the walls around no longer are
	for (I = 0; I < ArrayCount(Close) - 1 && Close[I] != None && Close[I] != Shape; I++);
	if (Close[I] == None) { Close[I] = Shape; Distant[I] = Mesh(DynamicLoadObject("EnhancedLife.F" $ Mid(Shape.Name, 1), class'Mesh', true)); if (Distant[I] == None) Distant[I] = Shape; }
	A.Skin = Finer(A.Skin);
	for (I = 0; I < ArrayCount(A.MultiSkins); I++) if (A.MultiSkins[I] != None) A.MultiSkins[I] = Finer(A.MultiSkins[I]);
}
// Those far away get by with a lighter model
function Lighten()
{
	local Pawn P; local Carcass C;
	foreach AllActors(class'Pawn', P) Fit(P);
	foreach AllActors(class'Carcass', C) Fit(C);
}
function Fit(Actor A)
{
	local int I; local float Far; local Mesh Shape;
	if (A.Mesh == None || A.bHidden) return;
	Far = VSize(A.Location - Me.Location) / FMax(A.DrawScale, 0.1);
	for (I = 0; I < ArrayCount(Close) && Close[I] != None; I++)
	{
		if (A.Mesh == Close[I] && Far > 700) Shape = Distant[I]; else if (A.Mesh == Distant[I] && Far < 600) Shape = Close[I]; else continue;
		A.Mesh = Shape; return;
	}
}
function Texture Finer(Texture X)
{
	local Texture Y;
	if (X != None) Y = Texture(DynamicLoadObject("EnhancedLife." $ X.Name, class'Texture', true));
	if (Y != None) return Y;
	return X;
}

// ---- lights that move

function Watch(Actor A) { Shining[Last] = A; Last = (Last + 1) % ArrayCount(Shining); }
function Shine(float Delta)
{
	local int I, K, N; local float Score, Best[3]; local Actor A, Is[3]; local bool bAny;
	if (Lamp[0] == None) Kindle();
	for (I = 0; I < ArrayCount(Shining); I++)
	{
		A = Shining[I];
		if (A == None || A.bDeleteMe || A.LightType == LT_None || A.LightBrightness == 0) continue;
		Score = A.LightBrightness * (A.LightRadius + 4) / (VSize(A.Location - Me.Location) + 200);
		if (Score < 0.3) continue;
		for (K = 0; K < 3; K++)
			if (Score > Best[K])
			{
				for (N = 2; N > K; N--) { Best[N] = Best[N - 1]; Is[N] = Is[N - 1]; }
				Best[K] = Score; Is[K] = A;
				break;
			}
	}
	for (K = 0; K < 3; K++)
	{
		if (Is[K] == None && Lamp[K].Of == None) continue;
		Lamp[K].Follow(Is[K]); bAny = true;
	}
	if (!bAny) return;
	Again -= Delta;
	if (Again <= 0) { Again = 0.05; Spread(); }
	for (K = 0; K < 3; K++) Throw(K);
}
function Kindle()
{
	local int I; local EnhancedNotice N; local EnhancedLamp L; local EnhancedGlow G; local EnhancedShadow S; local Pawn P; local Carcass C;
	foreach AllActors(class'EnhancedLamp', L) L.Destroy(); // left over in a saved game
	foreach AllActors(class'EnhancedGlow', G) G.Destroy();
	foreach AllActors(class'EnhancedShadow', S) if (S.Lamp != None || S.Mod == None) S.Destroy();
	for (I = 0; I < ArrayCount(Lamp); I++) Lamp[I] = Spawn(class'EnhancedLamp');
	for (I = 0; I < ArrayCount(Glow); I++) { Glow[I] = Spawn(class'EnhancedGlow'); Glow[I].bHidden = true; }
	N = Spawn(class'EnhancedNotice'); N.Mod = self;
	foreach AllActors(class'Pawn', P) Flesh(P);
	foreach AllActors(class'Carcass', C) Flesh(C);
}
// The models that the lamps reach are drawn once more, with their light
function Spread()
{
	local int I, K, N; local float R; local vector P, D; local string S; local Mesh Shape; local bool bIn, bGround;
	for (I = 0; I < Models && N < ArrayCount(Glow); I++)
	{
		if (Piece[I].bHidden) continue;
		bIn = false;
		for (K = 0; K < 3 && !bIn; K++)
		{
			if (Lamp[K].Of == None) continue;
			P = Lamp[K].Location; R = Lamp[K].Reach();
			D.X = FMax(FMax(Box[I].Min.X - P.X, P.X - Box[I].Max.X), 0); D.Y = FMax(FMax(Box[I].Min.Y - P.Y, P.Y - Box[I].Max.Y), 0); D.Z = FMax(FMax(Box[I].Min.Z - P.Z, P.Z - Box[I].Max.Z), 0);
			bIn = VSize(D) < R;
		}
		if (!bIn || VSize((Box[I].Min + Box[I].Max) * 0.5 - Me.Location) > 3000) continue;
		S = Left(A[I].N, 4);
		if (S == "Gras" || S == "Shad") continue;
		if (Glow[N].Of != I + 1)
		{
			bGround = S == "Rock" || S == "Hous" || S == "Wall" || S == "Hull" || S == "Pool" || S == "Move";
			if (bGround) Shape = Mesh(DynamicLoadObject(Art $ ".G" $ A[I].N $ "a", class'Mesh', true)); else Shape = Piece[I].Mesh;
			bGround = bGround && Shape != None;
			if (Shape == None) Shape = Piece[I].Mesh;
			Glow[N].SetLocation(Piece[I].Location); Glow[N].Mesh = Shape; Glow[N].Of = I + 1;
			Glow[N].SetRotation(Piece[I].Rotation);
			if (bGround) Glow[N].Style = STY_Normal; else Glow[N].Style = STY_Translucent; // the first kind is translucent by itself: shadows can fall on it
		}
		if (Away[I] == 2) { Glow[N].SetLocation(Piece[I].Location); Glow[N].SetRotation(Piece[I].Rotation); }
		Glow[N].bHidden = false;
		N++;
	}
	for (I = N; I < ArrayCount(Glow); I++) { Glow[I].bHidden = true; Glow[I].Of = 0; }
}
function AttachGlow(Projector S, EnhancedMesh M)
{
	local int I;
	for (I = 0; I < ArrayCount(Glow); I++)
		if (Glow[I].Of > 0 && Piece[Glow[I].Of - 1] == M && Glow[I].Style == STY_Normal) S.AttachActor(Glow[I]);
}
// The shadows that a lamp throws: of the two nearest to it, people or things
function Throw(int K)
{
	local Pawn P; local Actor Who[2]; local float D, Far[2], R, Size; local int I, M; local vector Way; local EnhancedShadow S;
	if (Lamp[K].Of != None)
	{
		R = Lamp[K].Reach(); Far[0] = R; Far[1] = R;
		foreach RadiusActors(class'Pawn', P, R, Lamp[K].Location)
		{
			if (P.bHidden && P != Me || P.Mesh == None) continue;
			D = VSize(P.Location - Lamp[K].Location);
			if (D < P.CollisionRadius + 8) continue;
			if (D < Far[0]) { Far[1] = Far[0]; Who[1] = Who[0]; Far[0] = D; Who[0] = P; } else if (D < Far[1]) { Far[1] = D; Who[1] = P; }
		}
		for (I = 0; I < ArrayCount(Glow); I++)
		{
			M = Glow[I].Of - 1;
			if (M < 0 || A[M].T == 0 || Piece[M].Sprite == None) continue;
			D = VSize(Piece[M].Location - Lamp[K].Location) * 1.5; // people first
			if (D > R || D < 45 || VSize(Box[M].Max - Box[M].Min) > 260) continue;
			if (D < Far[0]) { Far[1] = Far[0]; Who[1] = Who[0]; Far[0] = D; Who[0] = Piece[M]; } else if (D < Far[1]) { Far[1] = D; Who[1] = Piece[M]; }
		}
	}
	for (I = 0; I < 2; I++)
	{
		S = Cast[K * 2 + I];
		if (Who[I] == None) { if (S != None) S.Lift(); continue; }
		if (S == None || S.bDeleteMe || S.Owner != Who[I]) { if (S != None) S.Destroy(); S = Spawn(class'EnhancedShadow', Who[I]); S.Mod = self; S.Lamp = Lamp[K]; Cast[K * 2 + I] = S; }
		Way = Normal(Who[I].Location - Lamp[K].Location);
		D = VSize(Who[I].Location - Lamp[K].Location);
		if (EnhancedMesh(Who[I]) != None) { M = EnhancedMesh(Who[I]).Which; Size = VSize(Box[M].Max - Box[M].Min) * 1.1; } else Size = FMax(Who[I].CollisionHeight, Who[I].CollisionRadius) * 2.6;
		S.Lay(Way, FMax(R - D, 60), Size, 20 + 200 * (1 - Lamp[K].Bright * (1 - D / R)));
	}
}

// ---- what breaks

// A large monster does not go around a fence: what it walks against breaks
function Trample()
{
	local Pawn P; local int I, K; local vector D;
	foreach RadiusActors(class'Pawn', P, 3000, Me.Location)
	{
		if (Brute(P) == None && Skaarj(P) == None && Titan(P) == None || P.Health <= 0 || P.Physics != PHYS_Walking || VSize(P.Acceleration) < 20) continue;
		for (I = 0; I < Things; I++)
		{
			if (Broken[I] == 1 || T[I].bLight || T[I].Of != 0 && T[I].Of != 2 || T[I].Hole >= 0) continue;
			D = P.Location - T[I].P;
			if (Abs(D.X) > T[I].E.X + P.CollisionRadius + 12 || Abs(D.Y) > T[I].E.Y + P.CollisionRadius + 12 || Abs(D.Z) > T[I].E.Z + P.CollisionHeight) continue;
			for (K = T[I].First; K < T[I].First + T[I].Count; K++)
			{
				D = P.Location - Q[K].P; D.Z -= FClamp(D.Z, -P.CollisionHeight, P.CollisionHeight);
				D = D << Q[K].R; D.X -= FClamp(D.X, -Q[K].H.X, Q[K].H.X); D.Y -= FClamp(D.Y, -Q[K].H.Y, Q[K].H.Y); D.Z -= FClamp(D.Z, -Q[K].H.Z, Q[K].H.Z);
				if (VSize(D) > P.CollisionRadius + 10 || D Dot (P.Acceleration << Q[K].R) >= 0) continue; // D: from the nearest point of the piece to the monster
				Harm(I, 1000, Q[K].P, Normal(P.Acceleration) * P.Mass, 'Crushed', P); break;
			}
		}
	}
}

function Harm(int I, float Damage, vector At, vector Momentum, name Kind, Pawn By)
{
	local vector Push;
	if (Broken[I] == 1) return;
	if (T[I].Of == 4 || T[I].Of == 5)
	{
		Wake(I).PhysicsData.Impulse(Normal(Momentum) * FMin(VSize(Momentum) * 0.05, 250), At);
		if (T[I].Of == 5 && Health[I] > 0) { Health[I] -= Damage; if (Health[I] <= 0) Wake(I).Burst(At); }
		return;
	}
	if (T[I].Of == 3 && Kind != 'Exploded' && Damage < 60) return; // bullets do nothing to a wall
	Health[I] -= Damage;
	if (Health[I] > 0) { if (T[I].bLight && VSize(Momentum) > 10) Wake(I).PhysicsData.Impulse(Normal(Momentum) * FMin(VSize(Momentum) * 0.05, 250), At); return; }
	Push = Normal(Momentum) * FMin(Damage * 5, 450);
	Smash(I, At, Push, By);
}
function Smash(int I, vector At, vector Push, Pawn By)
{
	local int K, N; local EnhancedPart P; local Mesh Shape; local vector Out; local Fragment F; local class<Fragment> Chip; local vector D; local float Y, R; local EnhancedHinge J, Turned; local vector At2; local rotator R2; local EnhancedProp C; local string Grain;
	Broken[I] = 1; Here = -1;
	Loosen(I);
	foreach AllActors(class'EnhancedProp', C) if (C.Thing == I) C.Destroy();
	foreach AllActors(class'EnhancedHinge', J) { if (Hinge[J.Which].T == I + 1) Turned = J; else if (Hinge[J.Which].On == I + 1) Harm(Hinge[J.Which].T - 1, 1000, At, Push * 0.5, 'Exploded', By); }
	for (K = 0; K < Models; K++)
		if (A[K].T == I + 1) { Away[K] = 1; Piece[K].bHidden = true; Piece[K].Free(); }
	if (T[I].Hole >= 0)
		for (K = 0; K < Models; K++)
			if (A[K].N == ("Wall" $ T[I].Hole)) { Away[K] = 1; Piece[K].bHidden = true; }
			else if (A[K].N == ("Gap" $ T[I].Hole)) { Away[K] = 0; Piece[K].bHidden = false; }
	if (T[I].Hole < 0) Uncover(I);
	Firm(Now[I], 320);
	for (K = T[I].First; K < T[I].First + T[I].Count; K++)
	{
		At2 = Q[K].P; R2 = Q[K].R; if (Turned != None) Turned.Carry(At2, R2); else if (T[I].bLight) Carry(I, At2, R2); // a door that stands open breaks where it is, and so does what was moved
		P = Spawn(class'EnhancedPart',,, At2, R2);
		if (P == None) continue;
		P.Mod = self;
		Shape = Mesh(DynamicLoadObject(Art $ "." $ Q[K].N $ "a", class'Mesh')); P.Mesh = Shape;
		P.Sprite = Texture(DynamicLoadObject(Art $ ".L" $ Q[K].N, class'Texture'));
		P.bWood = Q[K].bWood; N++;
		if (Q[K].bRooted) continue;
		Out = Normal(At2 - At);
		if (T[I].Hole >= 0) // out of the wall first: the map still has it, and they would fall down inside it
		{
			D = H[T[I].Hole].Out; Y = (Q[K].P - H[T[I].Hole].P) Dot D; R = VSize(Q[K].H) * 0.7 + 3;
			if (Y < H[T[I].Hole].Deep * 0.5) { P.SetLocation(Q[K].P - D * (Y + R)); Out -= D; } else { P.SetLocation(Q[K].P + D * (H[T[I].Hole].Deep - Y + R)); Out += D; }
		}
		P.Fly(Q[K].H, Push * (0.3 + 0.7 * FRand()) * FMax(1 - VSize(At2 - At) / 260, 0.15) + Out * 60 * FRand() + vect(0,0,40) * FRand(), VRand() * 4 * FRand());
	}
	if (T[I].Of == 3) { Chip = class'WallFragments'; Grain = "NaliCast.wrcs"; } else if (T[I].Of == 1) P.PlaySound(Sound'GlassTink1', SLOT_None, 1.5,, 2200); else { Chip = class'WoodFragments'; Grain = "GenIn.Rotwood2"; }
	for (K = 0; K < 7 && Chip != None; K++)
	{
		F = Spawn(Chip,,, At + VRand() * 8 + Normal(Push) * -6);
		if (F == None) continue;
		F.Velocity = VRand() * 160 + vect(0,0,120) * FRand() + Push * 0.5;
		F.DrawScale = 0.25 + 0.35 * FRand(); F.Skin = Texture(DynamicLoadObject(Grain, class'Texture'));
		if (K < 2) F.PlaySound(F.ImpactSound, SLOT_None, 1.5,, 2200);
	}
	if (T[I].Hole >= 0) { Out = H[T[I].Hole].P + vect(0,0,55); Dust(Out - H[T[I].Hole].Out * 35, 45, 3, 0.8); Dust(Out + H[T[I].Hole].Out * (H[T[I].Hole].Deep + 35), 45, 3, 0.8); } // on both sides
	else if (T[I].Of == 1) Dust(Now[I], FMin(VSize(T[I].E), 30), 1, 1); else Dust(Now[I], FMin(VSize(T[I].E), 22), 2, 0.7);
	Log("ENHANCED broke " $ I $ " into " $ N $ " parts");
}
function Burn() { local int I; bBurns = true; for (I = 0; I < Array_Size(Fire); I++) Spawn(class'EnhancedFire',,, Fire[I].P, rot(0,0,0)).Start(Fire[I].Kind); }
function Dust(vector P, float Size, int Of, float Amount) { local EnhancedDust D; D = Spawn(class'EnhancedDust',,, P, rot(0,0,0)); if (D != None) D.Burst(Size, Of, Amount); }
// ---- what one can carry

// What the one who looks there gets hold of: one of our things, a body, or what the game lets one push about
function bool Take(Pawn P)
{
	local int I, Which; local float S, Best; local Decoration D, Is; local vector Eye, Way;
	Eye = P.Location + vect(0,0,1) * P.EyeHeight; Way = vector(P.ViewRotation); Best = 1; Which = -1;
	for (I = 0; I < Things; I++)
		if (T[I].bLight && Broken[I] == 0) { S = Reach(Eye, Way, Now[I], VSize(T[I].E) * 0.7); if (S < Best) { Best = S; Which = I; } }
	foreach RadiusActors(class'Decoration', D, 200, Eye)
	{
		if (D.bStatic || D.bHidden || D.Mass > 200 || !D.bPushable && Carcass(D) == None || EnhancedProp(D) != None) continue;
		S = Reach(Eye, Way, D.Location, FMax(D.CollisionRadius, D.CollisionHeight)); if (S < Best) { Best = S; Is = D; }
	}
	if (Is != None) Grip(P, Is); else if (Which >= 0) Grip(P, Wake(Which)); else return false;
	return true;
}
// How well something of that size can be got hold of there: 0 = right ahead, 1 = not at all
function float Reach(vector Eye, vector Way, vector P, float Size)
{
	local vector D, At, N; local float Off;
	D = P - Eye;
	if (VSize(D) > 105 + Size || D Dot Way < 0) return 1;
	Off = VSize(D - Way * (D Dot Way)) / (Size + 6);
	if (Off >= 1 || Trace(At, N, P, Eye, false) != None && VSize(At - P) > Size * 1.5 + 4) return 1; // the second: something is in between
	return Off * 0.7 + VSize(D) / 1000;
}
function Grip(Pawn P, Decoration D) // the game minds the weight of it, and that of the weapon in the other hand, and lets nobody take a body
{
	local Weapon W, None_; local float M; local bool bPush;
	W = P.Weapon; M = D.Mass; bPush = D.bPushable; P.Weapon = None_; D.Mass = FMin(M, 40); D.bPushable = true;
	D.GrabbedBy(P);
	P.Weapon = W; D.Mass = M; D.bPushable = bPush;
	Log("ENHANCED took " $ D $ " " $ (P.CarriedDecoration == D));
}
function EnhancedProp Wake(int I) // it moves from now on, and so does what stands on it
{
	local EnhancedProp C;
	foreach AllActors(class'EnhancedProp', C) if (C.Thing == I) { C.Still = 0; return C; }
	C = Spawn(class'EnhancedProp',,, Now[I], Turn[I]); C.Set(self, I);
	Here = -1;
	Loosen(I);
	return C;
}
function bool Airy(int I) { switch (Left(A[I].N, 4)) { case "Leaf": case "Card": case "Gras": case "Shad": case "Cord": case "Hang": return true; } return false; } // nothing lies on these
function Firm(vector P, float R) // the models around there become solid for what flies or falls: the map knows no shelf and no loft
{
	local int I;
	for (I = 0; I < Models; I++)
		if (Box[I].Min.X < P.X + R && Box[I].Max.X > P.X - R && Box[I].Min.Y < P.Y + R && Box[I].Max.Y > P.Y - R && Box[I].Min.Z < P.Z + R && Box[I].Max.Z > P.Z - R && Away[I] != 1 && (A[I].T == 0 && Away[I] != 2 || Piece[I].bCollideActors) && !Airy(I))
			Piece[I].Firm();
}
// The map's floor, on which things come to rest, is up to eight units off the ground one sees. This is how far to move the picture of something so that it lies on that. E: half its size. Near: the models around Known, kept from one call to the next
function float Settle(vector P, rotator R, vector E, out vector Known, out int Near[12])
{
	local int I, N; local float H, Gap; local vector X, Y, Z, At, M;
	if (VSize(P - Known) > 60)
	{
		Known = P;
		for (I = 0; I < Models && N < ArrayCount(Near); I++)
			if (A[I].T == 0 && Box[I].Min.X < P.X + 64 && Box[I].Max.X > P.X - 64 && Box[I].Min.Y < P.Y + 64 && Box[I].Max.Y > P.Y - 64 && Box[I].Min.Z < P.Z + 64 && Box[I].Max.Z > P.Z - 100 && Away[I] != 1 && Away[I] != 2 && !Airy(I))
				Near[N++] = I + 1;
		while (N < ArrayCount(Near)) Near[N++] = 0;
	}
	GetAxes(R, X, Y, Z); H = Abs(X.Z) * E.X + Abs(Y.Z) * E.Y + Abs(Z.Z) * E.Z; Gap = 16;
	for (I = 0; I < ArrayCount(Near) && Near[I] > 0; I++)
	{
		N = Near[I] - 1;
		if (P.X > Box[N].Min.X && P.X < Box[N].Max.X && P.Y > Box[N].Min.Y && P.Y < Box[N].Max.Y && Piece[N].MeshTrace(P, P - vect(0,0,1) * (H + 16), M, At) && M.Z > 0.5)
			Gap = FMin(Gap, P.Z - H - At.Z + FMin((H + 16) * 0.1, 4)); // the engine gives the place a tenth of the way too early, at most four units
	}
	if (Gap > 8) return Gap - 16; // it still falls
	return -Gap;
}
function Loosen(int I) // ponytail: takes things as upright boxes, also those that lie on their side
{
	local int K; local vector D;
	for (K = 0; K < Things; K++)
	{
		if (K == I || !T[K].bLight || Broken[K] == 1) continue;
		D = Now[K] - Now[I];
		if (Abs(D.X) < T[I].E.X + T[K].E.X && Abs(D.Y) < T[I].E.Y + T[K].E.Y && D.Z > T[K].E.Z && D.Z < T[I].E.Z + T[K].E.Z + 4) Wake(K);
	}
}
function Carry(int I, out vector P, out rotator R) // where something that belongs to it is now
{
	local vector X, Y, Z;
	GetAxes(R, X, Y, Z); R = OrthoRotation(X >> Turn[I], Y >> Turn[I], Z >> Turn[I]); P = Now[I] + ((P - T[I].P) >> Turn[I]);
}
// A wall of the map stays in the way also when there is a hole in it. Who walks into that is taken to the other side, and so is what flies into it
function Open(int I)
{
	local EnhancedGate G[2]; local vector P, At, N; local int K, Ways; local EnhancedMesh M; local EnhancedSlab S;
	foreach AllActors(class'EnhancedMesh', M) if (M.DrawType == DT_None && M.Thing == H[I].T) M.SetCollision(false, false, false); // what felt the blows
	foreach AllActors(class'EnhancedSlab', S) S.SetCollision(false, false, false); // creatures climb steps, but the search for ways doesn't know
	for (K = 0; K < 2; K++)
	{
		P = H[I].P + H[I].Out * (-1 + K * (H[I].Deep + 2)) + vect(0,0,0.5) * H[I].Tall;
		Pane[I * 2 + K] = Spawn(class'EnhancedPane',,, P, rotator(H[I].Out));
		Pane[I * 2 + K].Mod = self; Pane[I * 2 + K].Hole = I;
		Pane[I * 2 + K].DrawScale3D.X = 0.02; Pane[I * 2 + K].DrawScale3D.Y = H[I].Half * 0.02; Pane[I * 2 + K].DrawScale3D.Z = H[I].Tall * 0.01; Pane[I * 2 + K].SetCollision(true, false, false);
		P = H[I].P + H[I].Out * (-60 + K * (H[I].Deep + 120)) + vect(0,0,46);
		if (Trace(At, N, P - vect(0,0,300), P, false) != None) P = At + vect(0,0,42);
		G[K] = Spawn(class'EnhancedGate',,, P);
		if (G[K] != None) Ways += G[K].Settle();
	}
	foreach AllActors(class'EnhancedSlab', S) S.SetCollision(true, false, true);
	if (G[0] != None && G[1] != None) G[0].Join(G[1]);
	Log("ENHANCED opened wall " $ I $ ", " $ Ways $ " ways to it");
}
function bool Inside(int I, vector P) // is that point within the edge of the hole, seen along the way out?
{
	local vector Along;
	P -= H[I].P; Along.X = H[I].Out.Y; Along.Y = -H[I].Out.X;
	return Abs(P Dot Along) < H[I].Half && P.Z > 0 && P.Z < H[I].Tall;
}
// Where something that flies from P with the speed V leaves the wall on the other side; Wait: how long until it gets to it
function bool Beyond(int I, vector P, vector V, out vector Exit, out float Wait)
{
	local float Y, S;
	S = V Dot H[I].Out; Y = (P - H[I].P) Dot H[I].Out;
	if (Abs(S) < 0.02 * VSize(V)) return false;
	if (S > 0) { Wait = -Y / S; Exit = P + V * ((H[I].Deep - Y) / S); } else { Wait = (H[I].Deep - Y) / S; Exit = P + V * (-Y / S); }
	return Inside(I, P + V * Wait) && Inside(I, Exit);
}
function Pass(float Delta)
{
	local int I; local vector Mid, E; local Pawn P; local Projectile S; local float T;
	for (I = 0; I < Holes; I++)
	{
		if (Broken[H[I].T - 1] == 0) continue;
		if (Pane[I * 2] == None) Open(I);
		if (Peek == None && Me.myHUD != None) { Peek = EnhancedPeek(Me.myHUD.AddOverlay(class'EnhancedPeek', true)); Peek.Mod = self; }
		Mid = H[I].P + H[I].Out * (H[I].Deep * 0.5) + vect(0,0,0.5) * H[I].Tall;
		foreach RadiusActors(class'Pawn', P, 160, Mid) if (P.bCollideWorld && P.Health > 0) Step(I, P);
		foreach RadiusActors(class'Projectile', S, 500, Mid)
		{
			if (!Beyond(I, S.Location, S.Velocity, E, T)) continue;
			if (T > -0.01 && T < Delta * 2.5 + 30 / (VSize(S.Velocity) + 1)) S.SetLocation(E + Normal(S.Velocity) * 3);
		}
	}
}
function Step(int I, Pawn P)
{
	local vector D, Along; local float X, Y, Z, R;
	D = P.Location - H[I].P; R = P.CollisionRadius * (Abs(H[I].Out.X) + Abs(H[I].Out.Y)) + 8; // for the map everybody is a box along its axes
	Along.X = H[I].Out.Y; Along.Y = -H[I].Out.X;
	X = D Dot Along; Y = D Dot H[I].Out; Z = D.Z - P.CollisionHeight;
	if (Abs(X) > H[I].Half - 6 || Z < -30 || Z > H[I].Tall - 30 || P.CollisionRadius > H[I].Half || P.CollisionHeight * 2 > H[I].Tall + 8) return;
	if (Y < 0 && Y > -R && P.Acceleration Dot H[I].Out > 0) Y = H[I].Deep + R + 2 - Y;
	else if (Y > H[I].Deep && Y < H[I].Deep + R && P.Acceleration Dot H[I].Out < 0) Y = -R - 2 - Y;
	else return;
	Spawn(class'EnhancedStep').Take(P, P.Location + H[I].Out * Y + vect(0,0,4));
}
function Onwards(int I, int Damage, Pawn By, vector At, vector Momentum, name Kind)
{
	local vector Way, E, N; local float T; local Actor O;
	Way = Normal(Momentum);
	if (!Beyond(I, At, Way, E, T)) { if (Abs(T) < 4) { Spawn(class'WallHitEffect',,, At - Way * 9, rotator(-Way)); return; } E = At; }
	Pane[I * 2].SetCollision(false, false, false); Pane[I * 2 + 1].SetCollision(false, false, false);
	O = By.TraceShot(At, N, E + Way * 8000, E + Way * 2);
	Pane[I * 2].SetCollision(true, false, false); Pane[I * 2 + 1].SetCollision(true, false, false);
	if (O == None) return;
	if (O == Level || O.bWorldGeometry || Mover(O) != None) Spawn(class'WallHitEffect',,, At + N * 9, rotator(N));
	O.TakeDamage(Damage, By, At, Momentum, Kind);
}

// ---- the old surfaces

// They disappear with their texture; those that the models use get a finer grain
function Dress()
{
	local Texture X; local int I, N;
	bOn = true;
	Array_Size(Hidden, Array_Size(Hide)); Array_Size(Deeper, Array_Size(Deep)); Array_Size(Detail, Array_Size(Deep)); Array_Size(Macro, Array_Size(Deep));
	Texture'Crag'.DrawScale = 0.5;
	foreach AllObjects(class'Texture', X)
	{
		if (Left(string(X), 15) ~= "EnhancedArt.Mix") { X.DetailTexture = Texture'Grit'; X.MacroTexture = Texture'Crag'; } // two grounds in one
		for (I = 0; I < Array_Size(Hide); I++)
			if (X.Name == Hide[I].N && Left(string(X), Len(Hide[I].From)) ~= Hide[I].From) { Hidden[I] = X; X.bInvisible = true; N++; }
		for (I = 0; I < Array_Size(Deep); I++)
			if (X.Name == Deep[I].N && Left(string(X), Len(Deep[I].From)) ~= Deep[I].From)
			{
				Deeper[I] = X; Detail[I] = X.DetailTexture; Macro[I] = X.MacroTexture;
				X.DetailTexture = Texture'Grit';
				if (I < Twice) X.MacroTexture = X; else X.MacroTexture = Texture'Crag';
			}
	}
	Log("ENHANCED " $ Models $ " models, " $ N $ " surfaces hidden");
}
// The textures of the game stay in memory for the next level, also if that one is played without the mod
event NotifyLevelChange()
{
	local int I;
	if (!bOn) return;
	bOn = false;
	for (I = 0; I < Array_Size(Hide); I++) if (Hidden[I] != None) Hidden[I].bInvisible = false;
	for (I = 0; I < Array_Size(Deep); I++) if (Deeper[I] != None) { Deeper[I].DetailTexture = Detail[I]; Deeper[I].MacroTexture = Macro[I]; }
}
defaultproperties
{
	Here=-1
	Weak=60
}
