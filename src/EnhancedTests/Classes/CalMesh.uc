class CalMesh extends Actor;
#exec TEXTURE IMPORT NAME=CalGrey FILE="../EnhancedTests/Textures/CalGrey.png" MIPS=ON
#exec TEXTURE IMPORT NAME=CalLight FILE="../EnhancedTests/Textures/CalLight.png" MIPS=OFF
#exec MESH MODELIMPORT STATICMESH MODELFILE="../EnhancedTests/Models/Plate.obj" UV2="../EnhancedTests/Models/Plate_uv2.obj" NAME=Plate
#exec STATICMESH UV2 MESH=Plate MODE=UV2_TextureOverlay STYLE=STY_Modulated
#exec MESHMAP SETTEXTURE MESHMAP=Plate NUM=0 TEXTURE=CalGrey
defaultproperties
{
	DrawType=DT_Mesh
	Mesh=StaticMesh'Plate'
	Sprite=Texture'CalLight'
	bUnlit=true
	RemoteRole=ROLE_None
}
