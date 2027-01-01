#include "Texture.h"
#include "Window.h"

Texture::Texture(const char* path, OBDEnums::TextureTypes type) {
	texture = nullptr;
	if (strchr(path,'.') != NULL) {
		texture = Window::Instance()->getEngine()->createTexture(type, path);
	}
}

Texture::~Texture() {
    /*if (texture != nullptr) delete texture;
	texture = nullptr;*/
}

OBDTexture *Texture::getTexture() {
    return texture;
}