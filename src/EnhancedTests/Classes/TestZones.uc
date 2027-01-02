// Only for our own checks: what each zone of the level does to sounds
class TestZones extends Mutator;
var float Wait; var PlayerPawn P; var int Done;
function Tick(float Delta)
{
	local ZoneInfo Z; local AmbientSound A; local PathNode N; local int Count[64], I; local Actor O; local string S; local Texture T;
	Wait += Delta; if (Wait < 1 || Done > 0) return; Done = 1;
	foreach AllActors(class'PlayerPawn', P) break;
	foreach AllActors(class'Actor', O) Count[O.Region.ZoneNumber]++;
	foreach AllActors(class'ZoneInfo', Z)
	{
		S = ""; for (I = 0; I < 6; I++) S = S $ Z.Delay[I] $ ":" $ Z.Gain[I] $ " ";
		Log("TRIAL zone " $ Z.Region.ZoneNumber $ " " $ Z.Name $ " at " $ Z.Location $ " actors " $ Count[Z.Region.ZoneNumber] $ " water " $ Z.bWaterZone $ " reverb " $ Z.bReverbZone $ " gain " $ Z.MasterGain $ " efx " $ Z.EFXAmbients $ " fog " $ Z.ViewFog $ " | " $ S);
	}
	for (I = 0; I < 64; I++) if (Count[I] > 0) Log("TRIAL count " $ I $ " " $ Count[I]);
	foreach AllActors(class'Actor', O) if (O.AmbientSound != None) Log("TRIAL sound " $ O.Name $ " zone " $ O.Region.ZoneNumber $ " " $ O.AmbientSound $ " at " $ O.Location $ " r " $ O.SoundRadius $ " v " $ O.SoundVolume $ " p " $ O.SoundPitch);
	foreach AllActors(class'PathNode', N)
	{
		T = None; N.TraceSurfHitInfo(N.Location, N.Location - vect(0,0,120),,, T);
		if (T != None) Log("TRIAL step " $ T $ " type " $ T.SurfaceType $ " sound " $ T.FootstepSound[0] $ " zone " $ N.Region.ZoneNumber);
	}
	P.ConsoleCommand("exit");
}
