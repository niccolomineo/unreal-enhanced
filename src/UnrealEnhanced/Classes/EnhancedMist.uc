// Mist: slow puffs that rise and drift away from the rock
class EnhancedMist extends EnhancedSpray;
function Spread(float Wide, vector Out, color C)
{
	local int I;
	for (I = 0; I < 3; I++) ParticleTextures[I] = Texture(DynamicLoadObject("EnhancedLake.Mist" $ I, class'Texture'));
	Along(Wide, Out, 0.62); BoxLocation.Z = R(10, 60);
	BoxVelocity.X = R(Out.X * 30 - 45, Out.X * 60 + 45); BoxVelocity.Y = R(Out.Y * 30 - 45, Out.Y * 60 + 45); BoxVelocity.Z = R(25, 90);
	StartingScale = R(0.6 + Wide / 130, 1 + Wide / 70);
	Tint(C, 0.3);
}
defaultproperties
{
	MaxParticles=70
	LifetimeRange=(Min=5,Max=9)
	TimeScale(0)=(DrawScaling=0.6,Time=0)
	TimeScale(1)=(DrawScaling=2.2,Time=1)
	FadeInTime=0.12
	FadeOutTime=0.6
}
