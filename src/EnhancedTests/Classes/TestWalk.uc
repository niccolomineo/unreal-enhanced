// Walks somebody along given ways (?Ways=x,y,z>x,y_x,y,z>x,y...: from there towards there) and writes down where they get to; ?Around=x,y,z: what the level has there
class TestWalk extends Mutator;
var PlayerPawn P; var string Ways; var float T; var int Count; var vector To; var bool bOn;
function string Get(string K) { return Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), K); }
function float Cut(out string S, string Mark)
{
	local int I; local string R;
	I = InStr(S, Mark);
	if (I < 0) { R = S; S = ""; } else { R = Left(S, I); S = Mid(S, I + Len(Mark)); }
	return float(R);
}
function Chests() // stands for two seconds before each chest, looking at it from wherever there is room, then steps away
{
	local EnhancedHinge H; local int I, K; local vector V; local Inventory Inv;
	if (T < 1) return;
	T = -1;
	foreach AllActors(class'EnhancedHinge', H) if (H.bLid)
	{
		if (I == Count / 2)
		{
			if (Count % 2 == 0)
			{
				P.bCollideWorld = true; P.SetCollision(true, true, true);
				for (K = 0; K < 16; K++) { V = H.Mid + vector(rot(0,4096,0) * K) * 55; V.Z = H.Mid.Z + 22; if (P.SetLocation(V) && P.FastTrace(H.Mid + vect(0,0,10), P.Location)) break; }
				V = H.Mid - P.Location; V.Z -= P.EyeHeight; P.ViewRotation = rotator(V); P.SetPhysics(PHYS_None); P.Velocity = vect(0,0,0);
				Log("TRIAL chest " $ I $ " at " $ H.Mid $ " seen from " $ P.Location $ " creak " $ H.Creak $ " shut " $ H.Shut);
			}
			else
			{
				Log("TRIAL chest " $ I $ " open " $ H.Open $ " found " $ H.bFound); foreach H.RadiusActors(class'Inventory', Inv, 60) Log("TRIAL   in it: " $ Inv $ " at " $ Inv.Location $ " owner " $ Inv.Owner $ " state " $ Inv.GetStateName());
				P.SetLocation(P.Location + vect(0,0,3000));
			}
			Count++; return;
		}
		I++;
	}
	foreach AllActors(class'EnhancedHinge', H) Log("TRIAL at the end " $ H $ " open " $ H.Open $ " found " $ H.bFound);
	P.ConsoleCommand("exit"); T = -1000;
}
function Tick(float Delta)
{
	local vector V, N, P0, P1; local string S; local Actor A;
	if (P == None)
	{
		foreach AllActors(class'PlayerPawn', P) break;
		Ways = Get("Ways"); S = Get("Around");
		if (P != None) P.ReducedDamageType = 'All';
		if (S != "") { V.X = Cut(S, ","); V.Y = Cut(S, ","); V.Z = Cut(S, ","); foreach RadiusActors(class'Actor', A, 130, V) if (!A.IsA('EnhancedMesh')) Log("TRIAL around: " $ A $ " at " $ A.Location $ " size " $ A.CollisionRadius $ " " $ A.CollisionHeight $ " tag " $ A.Tag); }
		S = Get("Over"); // ?Over=x,y,z,half: how high the map's ceiling is around there for somebody like the player
		if (S != "") { V.X = Cut(S, ","); V.Y = Cut(S, ","); V.Z = Cut(S, ","); To.X = Cut(S, ","); for (T = V.Y - To.X; T <= V.Y + To.X; T += 20) { Ways = ""; for (Delta = V.X - To.X; Delta <= V.X + To.X; Delta += 20) { N.X = Delta; N.Y = T; N.Z = V.Z; if (Trace(P0, P1, N + vect(0,0,300), N, false, vect(17,17,1)) == None) P0.Z = 9999; Ways = Ways $ " " $ int(P0.Z - V.Z); } Log("TRIAL over y " $ T $ " from x " $ (V.X - To.X) $ ":" $ Ways); } Ways = ""; }
		if (Get("Things") == "1") foreach AllActors(class'Actor', A) if (Decoration(A) != None || Inventory(A) != None) Log("TRIAL thing " $ A.Class.Name $ " " $ A.Mesh.Name $ " scale " $ A.DrawScale $ " high " $ (A.GetBoundingBox(true).Max.Z - A.GetBoundingBox(true).Min.Z) $ " wide " $ (A.GetBoundingBox(true).Max.X - A.GetBoundingBox(true).Min.X) $ " at " $ A.Location);
		return;
	}
	T += Delta;
	if (Get("Chests") == "1") { Chests(); return; }
	if (!bOn && T > 1)
	{
		if (Ways == "") { Log("TRIAL walked"); P.ConsoleCommand("exit"); Ways = "-"; return; }
		if (Ways == "-") return;
		V.X = Cut(Ways, ","); V.Y = Cut(Ways, ","); V.Z = Cut(Ways, ">"); To.X = Cut(Ways, ","); To.Y = Cut(Ways, "_"); Count++;
		P.GotoState('PlayerWalking'); P.bCollideWorld = true; P.SetCollision(true, true, true);
		if (!P.SetLocation(V)) Log("TRIAL way " $ Count $ ": no room there");
		P.SetPhysics(PHYS_Falling); P.Velocity = vect(0,0,0); T = 0; bOn = true; Log("TRIAL way " $ Count $ " from " $ P.Location);
	}
	else if (bOn && T > 0.8)
	{
		if (int(T * 20) != int((T - Delta) * 20) && Get("All") == "1") { A = P.Trace(V, N, P.Location + vect(0,0,200), P.Location, true, vect(17,17,39)); Log("TRIAL   over it " $ A $ " " $ (V.Z - P.Location.Z)); A = P.Trace(V, N, P.Location + Normal((To - P.Location) * vect(1,1,0)) * 60 + vect(0,0,18), P.Location + vect(0,0,18), true, vect(17,17,39)); Log("TRIAL   before it " $ A $ " " $ VSize(V - P.Location)); Log("TRIAL   at " $ P.Location $ " on " $ P.Base $ " " $ P.Base.Mesh $ " blocks " $ P.Base.bBlockActors $ P.Base.bBlockPlayers $ " physics " $ P.Physics $ " speed " $ P.Velocity); } V = To - P.Location; V.Z = 0;
		if (VSize(V) < 12 || T > 6) { Log("TRIAL way " $ Count $ " ends at " $ P.Location $ " (half height " $ P.CollisionHeight $ ", radius " $ P.CollisionRadius $ ", eyes " $ P.BaseEyeHeight $ ", " $ P.Class.Name $ ")" $ " standing on " $ P.Base $ " after " $ T $ " s, short of it by " $ int(VSize(V))); bOn = false; T = 0.5; return; }
		P.ViewRotation = rotator(V); P.SetRotation(P.ViewRotation); P.bPressedJump = false; P.aBaseY = 0; P.bWasForward = false;
		P.Acceleration = Normal(V) * P.AccelRate; P.Velocity.X = Normal(V).X * FMin(P.GroundSpeed, 300) ; P.Velocity.Y = Normal(V).Y * FMin(P.GroundSpeed, 300); // ponytail: pushed instead of keys pressed; the engine walks them all the same
	}
}
