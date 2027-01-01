#ifndef MOUNTAINS_H
#define MOUNTAINS_H

#include <OBDEngine/OBDMesh.h>

#include <Types.h>
#include <GraphicEngine/Terrain.h>

/**
 * @brief The mountains around the map. The terrain ends suddenly, and this is what is seen out of it. They start
 * with the height of its border, and they have its material. They are only an image: nobody can be there, and the
 * clicks on them are not on the terrain.
 */
class Mountains {
    public:
        // The terrain, with its final size and its textures. It has to be deleted after this
        Mountains(Terrain *terrain);
        ~Mountains();
    private:
        OBDMesh *mesh;
        GLuint vao, vertexBuffer, indexBuffer;
};

#endif
