// Water thrown up, that falls back
class EnhancedDrops extends EnhancedSpray;
function Spread(float Wide, vector Out, color C)
{
	local int I;
	ParticleTextures[0] = Texture(DynamicLoadObject("EnhancedLake.Drops", class'Texture'));
	for (I = 0; I < 2; I++) ParticleTextures[1 + I] = Texture(DynamicLoadObject("EnhancedLake.Mist" $ I, class'Texture'));
	Along(Wide, Out, 0.72); BoxLocation.Z = R(0, 20);
	BoxVelocity.X = R(Out.X * 40 - 50, Out.X * 90 + 50); BoxVelocity.Y = R(Out.Y * 40 - 50, Out.Y * 90 + 50); BoxVelocity.Z = R(70 + Wide * 0.1, 130 + Wide * 0.35);
	ParticleAcceleration.Z = R(-300, -260);
	StartingScale = R(0.5 + Wide / 500, 0.9 + Wide / 250);
	Tint(C, 0.7);
}
defaultproperties
{
	MaxParticles=90
	LifetimeRange=(Min=0.8,Max=1.5)
	TimeScale(0)=(DrawScaling=0.6,Time=0)
	TimeScale(1)=(DrawScaling=1.5,Time=1)
	FadeInTime=0.08
	FadeOutTime=0.5
}
