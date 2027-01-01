#version 330 core

#define MAX_LIGHTS 64
#define FIRST_LIGHTS 10
#define MORE_LIGHTS (MAX_LIGHTS - FIRST_LIGHTS)

// Data structs
struct myLight {
    vec4 position;
    vec4 intensity;

	float ambientCoeficient;
	float attenuationCoeficient;

	int type;

	float innerCosine;
};

struct myMaterial {
    vec4 ambientColor;
    vec4 diffuseColor;
    vec4 specularColor;

	float shininess;
	float opacity;
};

struct myTexture {
    int haveDiffuseTexture;
    int haveAmbientOclusionsTexture;
    int haveSpecularTexture;
    int haveAlphaTexture;
};

// Interpolated values from the vertex shaders
in vec3 vertexPosition_out;
in vec3 vertexNormal_out;
in vec2 vertexUV_out;

in vec3 normalizedVertexPosition_out;

// Ouput data
layout(location = 0) out vec4 FragColor;

// Buffers
layout (std140) uniform LightBuffer {
    myLight lights[FIRST_LIGHTS];
    vec4 spots[FIRST_LIGHTS]; // Direccion de cada foco y coseno de su angulo
    myLight moreLights[MORE_LIGHTS]; // El resto de las luces
    vec4 moreSpots[MORE_LIGHTS];
};

layout (std140) uniform MaterialBuffer {
    myMaterial material;
};

layout (std140) uniform TextureBuffer {
    myTexture tex;
};

// Uniforms
uniform int lightAmount;
uniform vec3 cameraPosition;

// Range of the selected building, that is not in the shader of OBDEngine. It is set by Terrain
uniform vec3 rangeCircle; // x and z of its center, and radius. 0 to not draw it
uniform vec3 rangeColor;

// Samplers
uniform sampler2D textureDiffuse;
uniform sampler2D textureOclusions;
uniform sampler2D textureSpecular;
uniform sampler2D textureAlpha;

// Of the point that is being drawn
vec3 normal;

// Size in the map of the piece of ground that is repeated
#define GROUND_SIZE 1100.0

// The terrain of the maps with a detail texture, that Terrain marks with this alpha
bool isGround() {
    return material.diffuseColor.a < 0.5 && tex.haveAmbientOclusionsTexture == 1;
}

// From -1 to 1, without repeating itself
float wave(vec2 p) {
    return (sin(dot(p, vec2(1.3, 0.7))) + sin(dot(p, vec2(-0.8, 1.9)) + 1.0) + sin(dot(p, vec2(2.3, -1.1)) + 2.0)) / 3.0;
}

// Rock with the colors of the map. The detail has the slope in red and green, the light in blue and the
// crystal in alpha. It is in textureOclusions, because the engine has no other place for it
void drawGround(out vec3 color, out vec3 specular, out vec3 glow) {
    vec2 place = vertexPosition_out.xz / GROUND_SIZE;
    const mat2 turn = mat2(0.8, 0.6, -0.6, 0.8);
    vec4 detail = texture(textureOclusions, place);
    vec4 turned = texture(textureOclusions, turn * place + 0.37);
    vec2 slope = detail.rg * 2.0 - 1.0;

    // So that it is not noticed that it is repeated, some zones have it turned, and others have no crystals
    float other = smoothstep(-0.15, 0.15, wave(place * 1.7));
    slope = mix(slope, (turned.rg * 2.0 - 1.0) * turn, other);
    detail = mix(detail, turned, other);
    detail.a *= smoothstep(0.0, 0.25, wave(place.yx * 2.3 + 5.0));
    // And there are lighter and darker ones
    float patches = texture(textureOclusions, turn * place * 0.23).b;

    normal = normalize(normal + vec3(slope.x, 0.0, slope.y) * 1.1);

    // Only the zones of color of the map: its drawings are too small for being seen from near
    vec3 zone = textureLod(textureDiffuse, vertexUV_out, 4.5).rgb;
    color = zone * 1.5 * (2.0 * detail.b) * (0.5 + patches);

    vec3 crystal = mix(vec3(0.10, 0.45, 0.60), vec3(0.25, 0.75, 0.75), patches) * (0.3 + detail.b);
    color = mix(color, crystal, detail.a);
    // The lights of the maps come from above, and they would leave it flat
    color *= max(0.25, 1.0 + 0.9 * dot(slope, vec2(-0.6, -0.8)));
    specular = mix(vec3(0.06), vec3(0.8), detail.a);
    glow = crystal * detail.a * 0.25;
}

// FUNCION QUE CALCULA EL MODELO DE REFLEXION DE PHONG
vec3 Phong(myLight light, vec4 spot, vec3 ambientColor, vec3 surfaceColor, vec3 specularColor) {
    vec3 Ambient;
    vec3 Diffuse;
    vec3 Specular;
    vec3 dist;
    // Realizar diferentes calculos
    if (light.type == 1) {
        // Luz direccional
        dist = -light.position.xyz;
    } else {
        // Por defecto luz puntual
	    dist = light.position.xyz - vertexPosition_out; //3D distance
    }
	
    float d = sqrt(pow(dist.x, 2) + pow(dist.y, 2) + pow(dist.z, 2)); //1D Distance

    vec3 surfaceToLight = normalize(dist);
    vec3 surfaceToCamera = normalize(cameraPosition - vertexPosition_out);

	// COMPONENTE AMBIENTAL
    Ambient = light.intensity.rgb * ambientColor * light.ambientCoeficient;
  	
    // COMPONENTE DIFUSA
	float diffuseCoefficient = max(0.0, dot(normal, surfaceToLight));
    Diffuse = light.intensity.rgb * surfaceColor * diffuseCoefficient;

    // COMPONENTE ESPECULAR
	float specularCoefficient = 0.0;
	if (diffuseCoefficient > 0.0) {
		specularCoefficient = pow(max(0.0, dot(surfaceToCamera, reflect(-surfaceToLight, normal))), material.shininess);
	}
    Specular = light.intensity.rgb * specularColor * specularCoefficient;

	float attenuation = 1.0 / (1.0 + light.attenuationCoeficient * pow(d, 2)); //Attenuation
	if (light.type == 1) attenuation = 1.0; // Una luz direccional no tiene distancia
	if (light.type == 2) attenuation *= smoothstep(spot.w, light.innerCosine, dot(-surfaceToLight, spot.xyz)); // Foco
    return Ambient + (Diffuse + Specular) * attenuation;  
} 

// Side of the maps, that start in 0. In the engine, their z is negative
#define MAP_SIZE 10240.0

// The mountains that are out of the map. The light of the maps is almost the same everywhere, so without this they
// would have no shape. And the further they are, the more they look like the sky that is behind
vec3 drawDistance(vec3 color) {
    vec2 place = vec2(vertexPosition_out.x, -vertexPosition_out.z);
    vec2 away = max(max(-place, place - MAP_SIZE), 0.0);
    float outside = length(away);
    if (outside <= 0.0) return color;

    float light = 0.45 + 0.75 * max(0.0, dot(normalize(vertexNormal_out), normalize(vec3(-0.6, 0.7, 0.4))));
    color *= mix(1.0, light, smoothstep(0.0, 1200.0, outside));
    return mix(color, vec3(0.22, 0.21, 0.34), 0.85 * smoothstep(1500.0, 16000.0, outside));
}

// Only over the floor: it would climb the walls of what the circle goes through
vec3 drawRange(vec3 color) {
    float fromCenter = length(vertexPosition_out.xz - rangeCircle.xy);
    float pixel = fwidth(fromCenter);
    if (rangeCircle.z <= 0.0) return color;

    // From far away, the line is never thinner than two pixels
    float width = max(8.0, pixel);
    float line = 1.0 - smoothstep(width, width + pixel, abs(fromCenter - rangeCircle.z));
    float inside = 1.0 - step(rangeCircle.z, fromCenter);
    float floorOnly = smoothstep(0.05, 0.2, normalize(vertexNormal_out).y);
    return mix(color, rangeColor, max(0.9 * line, 0.1 * inside) * floorOnly);
}

void main(){
    vec4 surfaceColor;
    vec4 specularColor = vec4(0.0);
    vec3 glow = vec3(0.0);
    bool ground = isGround();

    // Interpolar entre vertices acorta la normal
    normal = normalize(vertexNormal_out);

    //Color difusa
    if (tex.haveDiffuseTexture == 1){
        surfaceColor = texture(textureDiffuse, vertexUV_out) * material.diffuseColor;
    } else {
        surfaceColor = material.diffuseColor;
    }

	//Color oclusiones ambientales
    if (tex.haveAmbientOclusionsTexture == 1 && !ground){
        surfaceColor = surfaceColor * texture(textureOclusions, vertexUV_out);
    }
    if (ground) drawGround(surfaceColor.rgb, specularColor.rgb, glow);
    // Solo cambia la luz ambiental
    vec3 ambientColor = surfaceColor.rgb * material.ambientColor.rgb;

	//Color especular
    if (tex.haveSpecularTexture == 1){
        specularColor = texture(textureSpecular, vertexUV_out) * material.specularColor;
    } else if (!ground) {
        specularColor = material.specularColor;
    }

    // Output color = addition of all the colors of the texture at the specified UV
    vec4 finalColor = vec4(0,0,0,0);
    for (int i = 0; i < lightAmount; i++){
        if (i < FIRST_LIGHTS) finalColor.rgb += Phong(lights[i], spots[i], ambientColor, surfaceColor.rgb, specularColor.rgb);
        else finalColor.rgb += Phong(moreLights[i - FIRST_LIGHTS], moreSpots[i - FIRST_LIGHTS], ambientColor, surfaceColor.rgb, specularColor.rgb);
    }

    finalColor.rgb += glow;

	if (tex.haveAlphaTexture == 1){
		finalColor.a = texture(textureAlpha, vertexUV_out).r; // Opaco en blanco, como map_d
	} else {
		finalColor.a = 1;
	}
	finalColor.a *= material.opacity;

    finalColor.rgb = drawRange(drawDistance(finalColor.rgb));
    FragColor = finalColor;
}
