// A pipe that leaks: every now and then steam shoots out of it
class EnhancedSteam extends EnhancedSpray transient;
var float Left; var bool bBlows;
function Aim(vector Way)
{
	local int I;
	for (I = 0; I < 3; I++) ParticleTextures[I] = Texture(DynamicLoadObject("EnhancedLake.Mist" $ I, class'Texture'));
	BoxVelocity.X = R(Way.X * 150 - 22, Way.X * 230 + 22); BoxVelocity.Y = R(Way.Y * 150 - 22, Way.Y * 230 + 22); BoxVelocity.Z = R(Way.Z * 150 - 22, Way.Z * 230 + 22);
	Left = 6 * FRand();
}
function Tick(float Delta)
{
	Left -= Delta; if (Left > 0) return;
	bBlows = !bBlows; bDisabled = !bBlows;
	if (!bBlows) { Left = 4 + 10 * FRand(); return; }
	Left = 0.7 + 1.8 * FRand(); PlaySound(Sound(DynamicLoadObject("AmbModern.OneShot.hiss" $ (4 + Rand(2)), class'Sound')), SLOT_None, 0.4,, 900, 0.9 + 0.3 * FRand());
}
defaultproperties
{
	MaxParticles=44
	bSpawnInitParticles=False
	bDisabled=True
	bStasisEmitter=False
	LifetimeRange=(Min=0.5,Max=1.3)
	VelocityLossRate=(X=1.6,Y=1.6,Z=1.6)
	ParticleAcceleration=(Z=(Min=20,Max=50))
	StartingScale=(Min=0.12,Max=0.2)
	TimeScale(0)=(DrawScaling=0.5,Time=0)
	TimeScale(1)=(DrawScaling=5,Time=1)
	ParticleColor=(X=(Min=0.16,Max=0.24),Y=(Min=0.17,Max=0.25),Z=(Min=0.18,Max=0.26))
	FadeInTime=0.03
	FadeOutTime=0.85
	VisibilityBox=(Min=(X=-250,Y=-250,Z=-250),Max=(X=250,Y=250,Z=250))
}
