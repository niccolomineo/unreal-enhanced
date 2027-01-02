// A zone for the ears alone: the game takes its echo from the zone the camera is in, and everything else goes on being where it was
class EnhancedRoom extends DynamicZoneInfo;
var bool bHeard, bOpen; var PlayerPawn Me; var EnhancedSound Ears;
function Tick(float Delta) { bOpen = true; Ears.Dull(); } // spawned after the player: after this in a turn, only the camera asks for the player's zone
simulated event bool FilterZone(vector Position, Actor ZoneActor)
{
	if (!bHeard || !bOpen || ZoneActor != Me || Position == Me.Location) return true;
	bOpen = false; return false;
}
// What it sounds like. Of: as EnhancedSteps.Of, 0 = under the sky. Far: how far the walls are on average. Open: how much of what is around is sky
function Shape(int Of, float Far, float Open)
{
	local float G;
	if (Of == 0) { if (Open > 0.3) EFXAmbients = REVERB_PRESET_MOUNTAINS; else EFXAmbients = REVERB_PRESET_QUARRY; G = 0.75 - Open; }
	else if (Of == 4) { if (Far < 260) EFXAmbients = REVERB_PRESET_WOODEN_SMALLROOM; else EFXAmbients = REVERB_PRESET_WOODEN_MEDIUMROOM; G = 0.45; }
	else if (Of == 3) { if (Far < 200) EFXAmbients = REVERB_PRESET_SPACESTATION_SMALLROOM; else if (Far < 420) EFXAmbients = REVERB_PRESET_SPACESTATION_MEDIUMROOM; else EFXAmbients = REVERB_PRESET_FACTORY_HALL; G = 0.5; }
	else if (Far < 200) { EFXAmbients = REVERB_PRESET_STONEROOM; G = 0.5; }
	else if (Far < 420) { EFXAmbients = REVERB_PRESET_STONECORRIDOR; G = 0.7; }
	else { EFXAmbients = REVERB_PRESET_CAVE; G = 0.8; }
	MasterGain = Clamp(255 * G * (1 - Open), 20, 255);
}
defaultproperties
{
	bNoDelete=False
	bReverbZone=True
	bScriptEvent=True
	ZoneAreaType=DZONE_Sphere
	SphereSize=200000
}
