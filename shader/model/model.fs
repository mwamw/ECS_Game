#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

// 来自 Mesh::Draw 的纹理贴图 uniform 变量: "material.texture_diffuse1"
struct TextureMaps {
    sampler2D texture_diffuse1;
    sampler2D texture_specular1;
};
uniform TextureMaps material;

// PBR 材质参数
uniform vec3 pbrAlbedo;           // 反照率（基础颜色）
uniform float pbrMetallic;        // 金属度 (0.0 - 1.0)
uniform float pbrRoughness;       // 粗糙度 (0.0 - 1.0)
uniform float pbrAO;              // 环境遮挡 (0.0 - 1.0)

// 平行光结构体
struct ParallelLight {
    vec3 direction;               // 光线方向
    vec3 color;                   // 光线颜色
    float intensity;              // 光线强度
};

// 点光源结构体
struct PointLight {
    vec3 position;                // 光源位置
    vec3 color;                   // 光源颜色
    float intensity;              // 光源强度
    float constant;               // 衰减常数项
    float linear;                 // 衰减一次项
    float quadratic;              // 衰减二次项
};

// 聚光灯结构体
struct SpotLight {
    vec3 position;                // 聚光灯位置
    vec3 direction;               // 聚光灯方向
    float cutOff;                 // 内切角
    float outerCutOff;            // 外切角
    vec3 color;                   // 光源颜色
    float intensity;              // 光源强度
    float constant;               // 衰减常数项
    float linear;                 // 衰减一次项
    float quadratic;              // 衰减二次项
};

uniform ParallelLight parallelLight;
uniform PointLight pointlight[4];
uniform SpotLight spotLight;
uniform vec3 viewPos;
uniform int useTexture;           // 是否使用纹理 (1: 是, 0: 否)
uniform int uselight;             // 是否使用光照 (1: 是, 0: 否)
uniform int numPointLights;       // 点光源数量
uniform int numSpotLights;        // 聚光灯数量

const float PI = 3.14159265359;

// Fresnel-Schlick 方程: 计算菲涅尔反射系数
vec3 fresnelSchlick(float cosTheta, vec3 F0) {
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

// GGX/Trowbridge-Reitz 分布: 计算法线分布函数
float DistributionGGX(vec3 N, vec3 H, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;

    float num = a2;
    float denom = (NdotH2 * (a2 - 1.0) + 1.0);
    denom = PI * denom * denom;

    return num / max(denom, 0.0001);
}

// Schlick-GGX 几何函数: 计算单向遮挡
float GeometrySchlickGGX(float NdotV, float roughness) {
    float r = (roughness + 1.0);
    float k = (r * r) / 8.0;

    float num = NdotV;
    float denom = NdotV * (1.0 - k) + k;

    return num / max(denom, 0.0001);
}

// Smith 几何函数: 计算双向遮挡 (视线方向和光线方向)
float GeometrySmith(vec3 N, vec3 V, vec3 L, float roughness) {
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float ggx2 = GeometrySchlickGGX(NdotV, roughness);
    float ggx1 = GeometrySchlickGGX(NdotL, roughness);

    return ggx1 * ggx2;
}

// PBR 光照计算: Cook-Torrance BRDF 模型
vec3 CalcPBRLight(vec3 N, vec3 V, vec3 L, vec3 radiance, vec3 albedo, float metallic, float roughness, vec3 F0) {
    vec3 H = normalize(V + L);

    float NDF = DistributionGGX(N, H, roughness);  // 法线分布
    float G = GeometrySmith(N, V, L, roughness);   // 几何遮挡
    vec3 F = fresnelSchlick(max(dot(H, V), 0.0), F0);  // 菲涅尔反射

    vec3 kS = F;                  // 镜面反射系数
    vec3 kD = vec3(1.0) - kS;     // 漫反射系数
    kD *= 1.0 - metallic;         // 金属材质无漫反射

    vec3 numerator = NDF * G * F;
    float denominator = 4.0 * max(dot(N, V), 0.0) * max(dot(N, L), 0.0) + 0.0001;
    vec3 specular = numerator / denominator;

    float NdotL = max(dot(N, L), 0.0);
    return (kD * albedo / PI + specular) * radiance * NdotL;
}

// 平行光 PBR 计算
vec3 CalcParallelLight(vec3 N, vec3 V, ParallelLight light, vec3 albedo, float metallic, float roughness, vec3 F0) {
    vec3 L = normalize(-light.direction);
    vec3 radiance = light.color * light.intensity;
    return CalcPBRLight(N, V, L, radiance, albedo, metallic, roughness, F0);
}

// 点光源 PBR 计算 (含衰减)
vec3 CalcPointLight(vec3 N, vec3 fragPos, vec3 V, PointLight light, vec3 albedo, float metallic, float roughness, vec3 F0) {
    if (light.intensity < 0.0001) return vec3(0.0);

    vec3 L = normalize(light.position - fragPos);
    float distance = length(light.position - fragPos);
    // 计算光线衰减: 1 / (c + l*d + q*d^2)
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * distance * distance);
    vec3 radiance = light.color * light.intensity * attenuation;

    return CalcPBRLight(N, V, L, radiance, albedo, metallic, roughness, F0);
}

// 聚光灯 PBR 计算 (含衰减和角度衰减)
vec3 CalcSpotLight(vec3 N, vec3 fragPos, vec3 V, SpotLight light, vec3 albedo, float metallic, float roughness, vec3 F0) {
    if (light.intensity < 0.0001) return vec3(0.0);

    vec3 L = normalize(light.position - fragPos);
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * distance * distance);

    // 计算聚光灯角度衰减
    float theta = dot(L, normalize(-light.direction));
    float epsilon = light.cutOff - light.outerCutOff;
    float intensity = clamp((theta - light.outerCutOff) / max(epsilon, 0.0001), 0.0, 1.0);

    vec3 radiance = light.color * light.intensity * attenuation * intensity;

    return CalcPBRLight(N, V, L, radiance, albedo, metallic, roughness, F0);
}

void main() {
    // 获取物体表面颜色
    vec3 albedo;
    vec4 texColor = texture(material.texture_diffuse1, TexCoords);
    if (useTexture == 1) {
        // 纹理颜色从 sRGB 转换到线性空间
        albedo = pow(texColor.rgb, vec3(2.2));
    } else {
        albedo = pbrAlbedo;
    }

    // 无光照模式: 仅输出颜色
    if (uselight == 0) {
        FragColor = vec4(albedo, 1.0);
        return;
    }

    // 计算法线和视线方向
    vec3 N = normalize(Normal);
    vec3 V = normalize(viewPos - FragPos);

    // F0: 材质表面的基础反射率
    vec3 F0 = vec3(0.04);
    F0 = mix(F0, albedo, pbrMetallic);

    vec3 Lo = vec3(0.0);  // 累加光照结果

    // 平行光贡献
    Lo += CalcParallelLight(N, V, parallelLight, albedo, pbrMetallic, pbrRoughness, F0);

    // 点光源贡献
    for (int i = 0; i < numPointLights; i++) {
        Lo += CalcPointLight(N, FragPos, V, pointlight[i], albedo, pbrMetallic, pbrRoughness, F0);
    }

    // 聚光灯贡献
    if (numSpotLights > 0) {
        Lo += CalcSpotLight(N, FragPos, V, spotLight, albedo, pbrMetallic, pbrRoughness, F0);
    }

    // 环境光
    vec3 ambient = vec3(0.09) * albedo * pbrAO;

    vec3 color = ambient + Lo;

    // HDR 色调映射 (Reinhard)
    color = color / (color + vec3(1.0));
    // Gamma 校正: 从线性空间转换到 sRGB
    color = pow(color, vec3(1.0 / 2.2));

    FragColor = vec4(color, 1.0);
}
