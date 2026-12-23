#include <GL/glew.h>

const char* LightingModelShaderSource()
{
    return R"(
uniform float materialAmbient;
uniform float materialDiffuse;
uniform float materialSpecular;
uniform float materialShininess;
uniform float materialRoughness;
uniform float materialReflectance;

vec3 phong(vec3 albedo, vec3 N, vec3 L, vec3 V, vec3 radiance)
{
    float NdotL = max(dot(N, L), 0.0);
    float diffuse = materialDiffuse * NdotL;
    float specular = 0.0;

    if (NdotL > 0.0)
    {
        vec3 R = reflect(-L, N);
        specular = materialSpecular * pow(max(dot(R, V), 0.0), materialShininess);
    }

    return albedo * radiance * (materialAmbient + diffuse + specular);
}

vec3 toon(vec3 albedo, vec3 N, vec3 L, vec3 radiance)
{
    float diff = 0.2 + max(dot(N, L), 0.0);
    float level;

    if (diff < 0.4)
        level = 0.3;
    else if (diff < 0.7)
        level = 1.0;
    else
        level = 1.3;

    return albedo * radiance * level;
}

vec3 cookTorrance(vec3 albedo, vec3 N, vec3 L, vec3 V, vec3 radiance)
{
    float NdotL = max(dot(N, L), 0.0);
    float NdotV = max(dot(N, V), 0.0);

    if (NdotL <= 0.0001 || NdotV <= 0.0001)
        return albedo * radiance * materialAmbient;

    vec3 H = normalize(L + V);
    float NdotH = clamp(dot(N, H), 0.0001, 1.0);
    float VdotH = clamp(dot(V, H), 0.0001, 1.0);

    float m2 = materialRoughness * materialRoughness;
    float NdotH2 = NdotH * NdotH;
    float D = exp((NdotH2 - 1.0) / (m2 * NdotH2)) /
        (4.0 * m2 * NdotH2 * NdotH2);

    float G = min(1.0, min(2.0 * NdotH * NdotV / VdotH, 2.0 * NdotH * NdotL / VdotH));

    float F = materialReflectance + (1.0 - materialReflectance) * pow(1.0 - VdotH, 5.0);

    float K = F * G * D / (NdotV * NdotL);
    float diffuse = materialDiffuse * (1.0 - F);

    return albedo * radiance * (materialAmbient + (diffuse + K) * NdotL);
}

vec3 shadeLight(vec3 albedo, vec3 N, vec3 V, LightSample light, int model)
{
    vec3 L = normalize(light.direction);

    if (model == 0)
        return phong(albedo, N, L, V, light.radiance);
    if (model == 1)
        return toon(albedo, N, L, light.radiance);

    return cookTorrance(albedo, N, L, V, light.radiance);
}

vec3 shadeSurface(vec3 albedo, vec3 position, vec3 normal, vec3 viewPosition, int model)
{
    vec3 N = normalize(normal);
    vec3 V = normalize(viewPosition - position);

    return shadeLight(albedo, N, V, pointLight(position), model) + shadeLight(albedo, N, V, directionalLight(position), model) + shadeLight(albedo, N, V, spotLight(position), model);
}
)";
}

void SetLightingModelUniforms(GLuint program, int model)
{
    glUniform1i(glGetUniformLocation(program, "lightingModel"), model);
    glUniform1f(glGetUniformLocation(program, "materialAmbient"), 0.1f);
    glUniform1f(glGetUniformLocation(program, "materialDiffuse"), model == 2 ? 0.35f : 0.8f);
    glUniform1f(glGetUniformLocation(program, "materialSpecular"), 0.6f);
    glUniform1f(glGetUniformLocation(program, "materialShininess"), 32.0f);
    glUniform1f(glGetUniformLocation(program, "materialRoughness"), 0.4f);
    glUniform1f(glGetUniformLocation(program, "materialReflectance"), 0.65f);
}
