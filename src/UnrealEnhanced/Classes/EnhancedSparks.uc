// A short circuit: sparks that fall and bounce, a crackle and a flash, which Enhanced lays on the walls around
class EnhancedSparks extends EnhancedSpray transient;
var float Age; var bool bOver;
function Fly()
{
	local string S;
	ParticleTextures[0] = Texture(DynamicLoadObject("EnhancedLake.Mote", class'Texture'));
	SetMaxParticles(14 + Rand(16));
	S = "elec5"; if (FRand() < 0.5) S = "ff3end2";
	PlaySound(Sound(DynamicLoadObject("AmbModern.OneShot." $ S, class'Sound')), SLOT_None, 0.5,, 1100, 1.1 + 0.5 * FRand());
}
function Tick(float Delta) // ponytail: as in EnhancedDust, the engine draws nothing that does not come again by itself
{
	Age += Delta;
	if (Age > 0.06 && !bOver) { bOver = true; Kill(); }
	LightBrightness = 230 * FMax(1 - Age / 0.16, 0);
	if (LightBrightness == 0) { LightType = LT_None; Disable('Tick'); }
}
defaultproperties
{
	bSpawnInitParticles=False
	ParticlesPerSec=500
	bStasisEmitter=False
	LifetimeRange=(Min=0.5,Max=1.5)
	BoxLocation=(X=(Min=-3,Max=3),Y=(Min=-3,Max=3),Z=(Min=-2,Max=0))
	BoxVelocity=(X=(Min=-110,Max=110),Y=(Min=-110,Max=110),Z=(Min=-90,Max=70))
	ParticleAcceleration=(Z=(Min=-560,Max=-500))
	ParticleCollision=ECT_HitWalls
	WallImpactAction=HIT_Bounce
	ParticleBounchyness=(X=0.4,Y=0.4,Z=0.3)
	StartingScale=(Min=0.05,Max=0.11)
	TimeScale(0)=(DrawScaling=1,Time=0)
	TimeScale(1)=(DrawScaling=0.4,Time=1)
	ParticleColor=(X=(Min=0.9,Max=1),Y=(Min=0.6,Max=0.85),Z=(Min=0.25,Max=0.5))
	FadeInTime=0.01
	FadeOutTime=0.5
	LightType=LT_Steady
	LightEffect=LE_NonIncidence
	LightBrightness=230
	LightHue=150
	LightSaturation=150
	LightRadius=9
}
