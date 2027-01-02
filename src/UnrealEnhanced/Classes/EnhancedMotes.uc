// What floats in the water around whoever dives
class EnhancedMotes extends EnhancedSpray;
function PostBeginPlay()
{
	Super.PostBeginPlay();
	ParticleTextures[0] = Texture(DynamicLoadObject("EnhancedLake.Mote", class'Texture'));
}
defaultproperties
{
	MaxParticles=140
	LifetimeRange=(Min=3,Max=6)
	BoxLocation=(X=(Min=-450,Max=450),Y=(Min=-450,Max=450),Z=(Min=-220,Max=220))
	BoxVelocity=(X=(Min=-9,Max=9),Y=(Min=-9,Max=9),Z=(Min=-6,Max=6))
	StartingScale=(Min=0.03,Max=0.1)
	ParticleColor=(X=(Min=0.15,Max=0.35),Y=(Min=0.35,Max=0.6),Z=(Min=0.3,Max=0.5))
	FadeInTime=0.3
	FadeOutTime=0.7
	bDisabled=True
	VisibilityBox=(Min=(X=-900,Y=-900,Z=-900),Max=(X=900,Y=900,Z=900))
}
