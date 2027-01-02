// What shoots out of a canister that was hit
class EnhancedJet extends EnhancedSteam transient;
function PostBeginPlay() { local int I; for (I = 0; I < 3; I++) ParticleTextures[I] = Texture(DynamicLoadObject("EnhancedLake.Mist" $ I, class'Texture')); AmbientSound = Sound(DynamicLoadObject("AmbModern.Looping.steam3", class'Sound')); }
function Aim(vector Way) { BoxVelocity.X = R(Way.X * 230 - 30, Way.X * 330 + 30); BoxVelocity.Y = R(Way.Y * 230 - 30, Way.Y * 330 + 30); BoxVelocity.Z = R(Way.Z * 230 - 30, Way.Z * 330 + 30); }
function Empty() { local Sound None_; AmbientSound = None_; Kill(); LifeSpan = 3; }
function Tick(float Delta);
defaultproperties
{
	bDisabled=False
	MaxParticles=70
	LifetimeRange=(Min=0.4,Max=1)
	SoundRadius=40
	SoundVolume=200
	SoundPitch=90
}
