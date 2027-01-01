#ifndef TERRAIN_H
#define TERRAIN_H

#include <OBDEngine/OBDTerrain.h>

#include <Types.h>
#include <GraphicEngine/Texture.h>
#include <MathEngine/Color.h>
#include <MathEngine/Vector2.h>
#include <MathEngine/Vector3.h>

class Terrain{
    public:
        Terrain(const char* heightMap);
        ~Terrain();

        // The detail is optional: a piece of ground of extras/groundGenerator, that is repeated. It has to be of
        // the type TEXTURE_OCLUSIONS, because the engine has no type for it
        void setTexture(Texture* terrainTexture, Texture* detailTexture);

        void setSize(Vector3<f32>);

        // How light its texture is: 1 is the one of the image. After setTexture
        void setBrightness(f32);

        // With its textures. It belongs to the terrain
        OBDMaterial *getMaterial();

        // Point of the terrain under the cursor. If there is none it returns false, and point does not change
        bool getPointCollision(Vector2<i32> cursor, Vector3<f32> &point);

        f32 getY(f32, f32);

        // Circle over the terrain, until it is hidden. There is only one
        void showRange(Vector2<f32> center, f32 radius, Color);
        void hideRange();

        /*scene::ITerrainSceneNode* getTerrain();*/
    private:
       OBDTerrain *t;

	   Texture *terrainTex;
	   Texture *detailTex;
};

#endif