// Only for our own checks: goes to places of every kind and tells what the mod makes of their sound. With tools/hear.sh one can measure it too
class TestSound extends Mutator;
var vector At[10]; var string What[10]; var int Step; var float Wait; var PlayerPawn P; var Enhanced E; var int Heard;
function Tick(float Delta)
{
	local EnhancedSound S; local EnhancedVoice V; local int N; local sound St; local byte Wet; local bool bStep; local name Z;
	if (P == None) { foreach AllActors(class'PlayerPawn', P) break; foreach AllActors(class'Enhanced', E) break; if (P != None) { P.ReducedDamageType = 'All'; P.SetCollision(false, false, false); P.bCollideWorld = false; P.GotoState('CheatFlying'); if (EnhancedRikers(E) != None) Ship(); } return; }
	Wait += Delta;
	if (Level.Game.ParseOption("?" $ Mid(Level.GetLocalURL(), InStr(Level.GetLocalURL(), "?") + 1), "Quiet") == "1") { E.Ears.Room[0].bHeard = false; E.Ears.Room[1].bHeard = false; E.Ears.Next = 99; E.Ears.bAll = false; E.Ears.Ray = 0; for (N = 0; N < 2; N++) { E.Ears.Leaves[N].SoundVolume = 0; E.Ears.Cricket[N].SoundVolume = 0; } N = 0; }
	if (Wait < 3) return;
	Wait = 0; S = E.Ears;
	if (Step > 0)
	{
		foreach AllActors(class'EnhancedVoice', V) if (V.AmbientSound == None) N++;
		bStep = class'EnhancedSteps'.Static.OverrideFootstep(P, St, Wet);
		if (P.CameraRegion.Zone == S.Room[0] || P.CameraRegion.Zone == S.Room[1]) Z = 'ours'; else Z = P.CameraRegion.Zone.Name;
		Log("TRIAL " $ What[Step - 1] $ ": of " $ S.Of $ " mean " $ int(S.Mean) $ " open " $ S.Open $ " heard " $ S.Room[0].bHeard $ S.Room[1].bHeard $ " echo " $ S.Room[S.Now].EFXAmbients $ " gain " $ S.Room[S.Now].MasterGain $ ", camera in " $ Z $ ", player in " $ P.Region.Zone.Name $ " " $ P.HeadRegion.Zone.Name $ ", step " $ bStep $ " " $ St $ ", voices " $ N $ ", crickets " $ S.Cricket[0].SoundVolume $ " " $ S.Cricket[1].SoundVolume $ ", leaves " $ S.Leaves[0].SoundVolume $ " fog " $ P.Region.Zone.ViewFog.X);
	}
	if (Step == ArrayCount(At) || What[Step] == "") { P.ConsoleCommand("exit"); return; }
	P.SetLocation(At[Step]); P.Velocity = vect(0,0,0); P.SetPhysics(PHYS_None); Step++;
	P.PlaySound(Sound'metwalk1', SLOT_None, 2);
}
function Put(string S, float X, float Y, float Z) { What[Step] = S; At[Step].X = X; At[Step].Y = Y; At[Step].Z = Z; Step++; }
function Ship() { Put("cell", -2545, 670, -202); Put("corridor", 2401, 106, -101); Put("sick bay", 96, -344, -203); Put("screens", 560, -560, -230); Put("crates", -364, -1475, -251); Put("shaft", -1350, -658, 336); Put("way out", -1001, -617, 336); What[Step] = ""; Step = 0; }
defaultproperties
{
	At(0)=(X=5700,Y=-7500,Z=-1160)
	What(0)="upper village"
	At(1)=(X=2598,Y=-12500,Z=-5700)
	What(1)="lower house"
	At(2)=(X=2319,Y=-6457,Z=-1150)
	What(2)="lift"
	At(3)=(X=2840,Y=576,Z=10)
	What(3)="mine"
	At(4)=(X=639,Y=-300,Z=-150)
	What(4)="before the mine"
	At(5)=(X=7785,Y=-8124,Z=-1500)
	What(5)="under water"
	At(6)=(X=1500,Y=-12400,Z=-5700)
	What(6)="lower village"
	At(7)=(X=-1100,Y=-4700,Z=-1060)
	What(7)="tunnel"
	At(8)=(X=3900,Y=-9200,Z=-1100)
	What(8)="under the ship"
}
