// The shadow of someone or something (Owner) on the mod's models and on the old surfaces. The engine's own only falls on the old ones, and straight down
class EnhancedShadow extends Projector transient;
var Enhanced Mod;
var EnhancedLamp Lamp;   // that it comes from; none = the sun and the sky
var ShadowBitMap Outline;
var EnhancedMesh Near[16]; // what it can fall on
var int Found;
var bool bOff; // others show more
var vector Looked, Was;
var float Size; // across, of a thing
function PostBeginPlay()
{
	Outline = Level.AllocateObj(class'ShadowBitMap');
	Outline.SetActor(Owner);
	Outline.SetShadowRes(128, 128);
	Outline.Softness = 1;
	ProjectTexture = Outline;
}
function Destroyed()
{
	if (Outline != None) { Outline.SetActor(Nobody()); Level.FreeObject(Outline); Outline = Nothing(); }
	Super.Destroyed();
}
function Actor Nobody() { local Actor A; return A; } // ponytail: this compiler dies on a plain None
function ShadowBitMap Nothing() { local ShadowBitMap B; return B; }
function Lift() { if (bHasAttached) DeattachPrjDecal(); Was = vect(0,0,0); }
// Lays it along the way the light goes, so far. Size: of who casts it, across. Weak: 0 = black, 255 = nothing left of it
function Lay(vector Way, float Far, float Size, int Weak)
{
	local int I; local float R;
	if (bHasAttached) DeattachPrjDecal();
	if (Weak >= 250) return;
	Outline.ProjectDirection = rotator(-Way);
	Outline.Gradience = Weak;
	ProjectorScale = Size * 2 / 128; Outline.ShadowScale = 1 / ProjectorScale;
	MaxDistance = Far;
	SetLocation(Owner.Location - Way * 20); SetRotation(rotator(Way));
	AttachPrjDecal();
	if (Found == 0 || Lamp != None || VSize(Looked - Owner.Location) > 24) 
	{
		if (Pawn(Owner) != None) R = Owner.CollisionRadius * 1.4; else R = Size * 0.5; // no more than it needs: every triangle of a piece it touches costs
		Looked = Owner.Location; Found = Mod.Around(Owner.Location, Owner.Location + Way * Far, R + 24, Near);
	}
	for (I = 0; I < Found; I++) if (EnhancedMesh(Owner) != None && Near[I].Thing > 0 && Near[I].Thing == EnhancedMesh(Owner).Thing) continue; else if (Lamp == None) AttachActor(Near[I]); else Mod.AttachGlow(self, Near[I]);
	DeattachActor(Owner);
}
event Tick(float Delta)
{
	local vector L; local int Weak;
	if (Owner == None || Owner.bDeleteMe) { Destroy(); return; }
	if (Lamp != None) return; // its lamp sees to it
	if (bOff || Owner.bHidden || Owner.Style == STY_Translucent || Owner.Mesh == None || Level.TimeSeconds - Owner.LastRenderedTime > 1 && Owner != Mod.Me || Mod.Me == None || VSize(Owner.Location - Mod.Me.Location) > 1000) { Lift(); return; }
	L = Owner.Location;
	Weak = Mod.Weak + (250 - Mod.Weak) * Square(VSize(L - Mod.Me.Location) / 1000); // it comes up slowly as one gets nearer
	if (L == Was) { Outline.Gradience = Weak; return; }
	Was = L;
	if (Size > 0) { Lay(Mod.LightAt(Owner), Size + 60, Size, Weak); return; }
	Lay(Mod.LightAt(Owner), Owner.CollisionHeight * 2.5 + 60, FMax(Owner.CollisionHeight, Owner.CollisionRadius) * 2.6, Weak);
}
defaultproperties
{
	ProjectStyle=STY_None
	bCollideActors=False
	bProjectMeshBackfaces=False
}
