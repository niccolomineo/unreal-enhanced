// Something one hears from somewhere
class EnhancedVoice extends Info;
#exec AUDIO IMPORT FILE="../UnrealEnhanced/Sounds/Rustle.wav" NAME=Rustle
function Loop(Sound S, float Reach, int Loud) { AmbientSound = S; SoundRadius = Reach / 25; SoundVolume = Loud; SoundPitch = 62 + Rand(6); }
defaultproperties
{
	bStatic=False
	bNoDelete=False
	RemoteRole=ROLE_None
}
