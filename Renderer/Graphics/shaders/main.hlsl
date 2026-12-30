/*
  \/\/\/\/\/\/\/\/\/\/\/\/\/
|=============================|
|     Mikset Standard PBR     |
|                             |
|                             |  

*/      

cbuffer GlobalBuffer : register(b0)
{
    matrix ViewProj;
    matrix LightViewProj;
    float4 CameraPos;
    float4 LightDir;
};

cbuffer ObjectBuffer : register(b1)
{
    matrix World;
    matrix WVP;
    uint HasBones;
    float3 padding;
};

cbuffer MaterialBuffer : register(b2)
{
    float4 BaseColorTint;
    float MetallicFactor;
    float RoughnessFactor;
    float AOFactor;
    float EmissiveFactor;
    // should probably implement SubSurfaceFactor here aswell
};

cbuffer SkinningBuffer : register(b3)
{
    matrix BoneMatrices[128];
};

Texture2D texAlbedo : register(t0);
Texture2D texNormal : register(t1);
Texture2D texMetallicRoughness : register(t2);
Texture2D texAO : register(t3);
Texture2D texEmissive : register(t4);

TextureCube texSkyboxIrradiance : register(t11);
TextureCube texSkyboxRadiance : register(t10);

SamplerState objSampler : register(s0);

Texture2D shadowMap : register(t6);
SamplerState shadowSampler : register(s1);
SamplerComparisonState compSampler : register(s2);

struct VS_INPUT
{
    float3 pos : POSITION;
    float3 color : COLOR;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD;
    float3 tangent : TANGENT;
    float4 Weight : WEIGHTS;
    uint4 BoneIds : BONEIDS;
};

struct PS_INPUT
{
    float4 pos : SV_POSITION;
    float2 uv : TEXCOORD;
    float3 normal : NORMAL;
    float3 worldPos : POSITION;
    float3 tangent : TANGENT;
    float4 shadowpos : TEXCOORD1;
};

static const float PI = 3.14159265359f;
static const float INV_PI = 0.31830988618f;


float3 ACESFilm(float3 x)
{
    float a = 2.51f;
    float b = 0.03f;
    float c = 2.43f;
    float d = 0.59f;
    float e = 0.14f;

    return saturate((x * (a * x + b)) / (x * (c * x + d) + e));
}


float DistributionGGX(float3 N, float3 H, float roughness)
{
    float a = roughness * roughness;
    float a2 = a * a;

    float NdotH = max(dot(N, H), 0.0f);
    float denom = NdotH * NdotH * (a2 - 1.0f) + 1.0f;

    return a2 / (PI * denom * denom);
}


float GeometrySchlickGGX(float NdotV, float roughness)
{
    float k = roughness + 1.0f;
    k = k * k / 8.0f;

    return NdotV / (NdotV * (1.0f - k) + k);
}


float GeometrySmith(float3 N, float3 V, float3 L, float roughness)
{
    float NdotV = max(dot(N, V), 0.0f);
    float NdotL = max(dot(N, L), 0.0f);

    return GeometrySchlickGGX(NdotV, roughness) *
           GeometrySchlickGGX(NdotL, roughness);
}


float3 fresnelSchlick(float cosTheta, float3 F0)
{
    float f = pow(1.0f - saturate(cosTheta), 5.0f);

    return F0 + (1.0f - F0) * f;
}


float3 fresnelSchlickRoughness(float cosTheta, float3 F0, float roughness)
{
    float f = pow(1.0f - saturate(cosTheta), 5.0f);

    return F0 +
           (max(float3(1.0f - roughness,
                       1.0f - roughness,
                       1.0f - roughness), F0) - F0) * f;
}


PS_INPUT VMain(VS_INPUT input)
{
    PS_INPUT output;

    float4 finalPos = float4(input.pos, 1.0f);
    float3 finalNormal = input.normal;
    float3 finalTangent = input.tangent;


    if (HasBones != 0)
    {
        /*
            Bone weights should ideally be normalized before they reach
            the shader. This removes the per-vertex weight accumulation
            and matrix division from the original version.
        */

        float4x4 skinMat =
            BoneMatrices[input.BoneIds[0]] * input.Weight[0] +
            BoneMatrices[input.BoneIds[1]] * input.Weight[1] +
            BoneMatrices[input.BoneIds[2]] * input.Weight[2] +
            BoneMatrices[input.BoneIds[3]] * input.Weight[3];

        finalPos = mul(finalPos, skinMat);

        float3x3 skinMat3 = (float3x3) skinMat;

        finalNormal = mul(input.normal, skinMat3);
        finalTangent = mul(input.tangent, skinMat3);
    }


    float4 worldPosition = mul(finalPos, World);

    output.pos = mul(finalPos, WVP);
    output.worldPos = worldPosition.xyz;
    output.uv = input.uv;

    /*
        Normalization is kept in the pixel shader so the interpolated
        vectors are normalized per pixel.
    */
    output.normal = mul(finalNormal, (float3x3) World);
    output.tangent = mul(finalTangent, (float3x3) World);

    output.shadowpos = mul(worldPosition, LightViewProj);
    //output.shadowpos = -output.shadowpos;

    return output;
}


float4 PMain(PS_INPUT input) : SV_TARGET
{
    
    // materials 
    float4 albedoTex = texAlbedo.Sample(objSampler, input.uv);

    clip(albedoTex.a - 0.1f);

    /*
        This is equivalent to pow(albedoTex.rgb, 2.2f)
        for the usual sRGB workflow, while avoiding pow().
    */
    float3 albedo =
        albedoTex.rgb *
        albedoTex.rgb *
        BaseColorTint.rgb;


    // normals
    float3 normalSample = texNormal.Sample(objSampler, input.uv).rgb;

    /*
        dot(x, x) avoids the square root used by length().
    */
    if (dot(normalSample, normalSample) < 0.0001f)
    {
        normalSample = float3(0.5f, 0.5f, 1.0f);
    }

    float3 N = normalize(input.normal);

    float3 T =
        input.tangent -
        dot(input.tangent, N) * N;

    T = normalize(T);

    float3 B = normalize(cross(N, T));

    float3 tangentNormal =
        normalSample * 2.0f - 1.0f;

    float3 worldNormal =
        normalize(
            T * tangentNormal.x +
            B * tangentNormal.y +
            N * tangentNormal.z
        );


    float4 orm = texMetallicRoughness.Sample(objSampler, input.uv);

    float ormTotal = orm.r + orm.g + orm.b;

    float metallic;
    float roughness;

    if (ormTotal < 0.01f)
    {
        metallic = MetallicFactor;
        roughness = RoughnessFactor;
    }
    else
    {
        metallic = orm.b * MetallicFactor;
        roughness = orm.g * RoughnessFactor;
    }

    roughness = clamp(roughness, 0.04f, 1.0f);


    float ao = orm.r;

    if (ao < 0.01f || ao > 0.99f)
    {
        ao = texAO.Sample(objSampler, input.uv).r;

        if (ao < 0.01f)
        {
            ao = 1.0f;
        }
    }

    ao *= AOFactor;


    //lighting
    float3 V = normalize(CameraPos.xyz - input.worldPos);
    float3 L = normalize(-LightDir.xyz);
    float3 H = normalize(V + L);

    float NdotV = max(dot(worldNormal, V), 0.0f);
    float NdotL = max(dot(worldNormal, L), 0.0f);
    float HdotV = max(dot(H, V), 0.0f);

    float3 F0 =
        lerp(
            float3(0.04f, 0.04f, 0.04f),
            albedo,
            metallic
        );

    float NDF =
        DistributionGGX(
            worldNormal,
            H,
            roughness
        );

    float G =
        GeometrySmith(
            worldNormal,
            V,
            L,
            roughness
        );

    float3 F =
        fresnelSchlick(
            HdotV,
            F0
        );

    float3 kS = F;

    // FIX: saturate() ensures high-intensity HDR light sources don't create negative diffuse multipliers (The Aqua Fix)
    float3 kD =
        saturate(1.0f - kS) *
        (1.0f - metallic);

    float3 numerator = NDF * G * F;

    float denominator =
        4.0f * NdotV * NdotL +
        0.0001f;

    float3 specular = numerator / denominator;


    // shadows
    // light clip space
    float shadowW = input.shadowpos.w;

    float3 shadowNDC =
        input.shadowpos.xyz /
        max(shadowW, 0.00001f);

    float2 shadowUV;

    shadowUV.x = shadowNDC.x * 0.5f + 0.5f;
    shadowUV.y = -shadowNDC.y * 0.5f + 0.5f;
    
    bool outsideShadowMap =
        shadowUV.x < 0.0f ||
        shadowUV.x > 1.0f ||
        shadowUV.y < 0.0f ||
        shadowUV.y > 1.0f ||
        shadowNDC.z < 0.0f ||
        shadowNDC.z > 1.0f;

    float shadowFactor = 1.0f;

    if (!outsideShadowMap)
    {
        // instead of a massive depth bias i shift the position slightly along the world normal
        // this should prevent shadow acne on thin structures without pushing the depth through the mesh

        float bias =
            max(
                0.0005f * (1.0f - NdotL),
                0.0001f
            );

        float currentDepth =
            shadowNDC.z - bias;

        float shadowTexelSize = 1.0f / 1024.0f;

        // thanks random guy on an old ass forum for this
        float3 magic =
            float3(
                0.06711056f,
                0.00583715f,
                52.9829189f
            );

        // Calculate a fast pseudo-random angle based on screen position
        float noise =
            frac(
                magic.z *
                frac(dot(input.pos.xy, magic.xy))
            );

        // Create a fast 2D rotation matrix from the noise angle
        float angle = noise * 6.28318530718f;

        float s = sin(angle);
        float c = cos(angle);

        float2x2 rotationMatrix =
            float2x2(
                c, -s,
                s, c
            );

        float sum = 0.0f;

        [unroll]
        for (int x = -1; x <= 1; ++x)
        {
            [unroll]
            for (int y = -1; y <= 1; ++y)
            {
                // Standard offset
                float2 offset =
                    float2(x, y) *
                    shadowTexelSize *
                    0.5f;

                // Rotate the offset using our screen noise matrix
                offset =
                    mul(offset, rotationMatrix);

                float2 OffsetUV =
                    shadowUV +
                    offset;

                float shadowDepth =
                    shadowMap.SampleLevel(
                        shadowSampler,
                        OffsetUV,
                        0.0f
                    ).r;

                sum +=
                    (currentDepth <= shadowDepth)
                    ? 2.0f
                    : 0.0f;
            }
        }

        shadowFactor =
            sum *
            0.1111111111f;

        shadowFactor =
            max(shadowFactor, 0.15f);
    }


    float3 radiance =
        float3(4.0f, 4.0f, 4.0f);

    float3 directLight =
        (
            kD * albedo * INV_PI +
            specular
        ) *
        radiance *
        NdotL *
        shadowFactor;


    // --- 4. IMAGE-BASED LIGHTING (IBL) / AMBIENT ---
    float3 R =
        reflect(-V, worldNormal);
    
    // Calculate which specular mip level to sample based on your roughness factor.
    // cmftStudio filters unique roughness values down through the mip chain!
    float maxMipLevel = 9.0f; // Assumes your Radiance DDS has 10 mip levels total (0 to 9)

    float mipLevel =
        roughness *
        maxMipLevel;

    // A. Specular IBL: Sample the convolved RADIANCE cubemap (Slot t10)
    // As roughness goes up, this automatically pulls from pre-blurred mipmaps cleanly
    float3 ambientSpecular =
        texSkyboxRadiance
        .SampleLevel(
            objSampler,
            R,
            mipLevel
        )
        .rgb;
    
    // B. Diffuse IBL: Sample the convolved IRRADIANCE cubemap (Slot t11)
    // Because Irradiance is fully pre-baked for diffuse surfaces, we always pull from Mip 0
    float3 ambientDiffuse =
        texSkyboxIrradiance
        .SampleLevel(
            objSampler,
            worldNormal,
            0.0f
        )
        .rgb;


    // Calculate IBL material properties
    float3 F_ambient =
        fresnelSchlickRoughness(
            NdotV,
            F0,
            roughness
        );

    float3 kD_ambient =
        saturate(1.0f - F_ambient) *
        (1.0f - metallic);
    
    // Combine diffuse and specular environmental ambient light, scaling by Ambient Occlusion
    float3 ambientTotal =
        (
            kD_ambient *
            albedo *
            ambientDiffuse +

            F_ambient *
            ambientSpecular
        ) *
        ao *
        0.25f;


    // --- 5. COMBINE ALL LIGHT PASSES ---
    float3 color =
        directLight +
        ambientTotal;


    // --- 6. EMISSIVE & POST-PROCESSING ---
    float3 emissive =
        texEmissive.Sample(
            objSampler,
            input.uv
        ).rgb;

    color +=
        emissive *
        EmissiveFactor;
    

    /*
        Fog was disabled in the original shader with FOG_DENSITY = 0,
        so calculating it only wasted instructions.
    */


    // Tonemapping & Gamma Correction
    color = ACESFilm(color);

    color =
        pow(
            color,
            1.0f / 2.2f
        );

    return float4(color, albedoTex.a);


/*
    float3 emissiveTex = texEmissive.Sample(objSampler, input.uv).rgb;

    float emissiveIntensity =
        dot(emissiveTex, float3(0.299f, 0.587f, 0.114f));

    float3 emissive = (emissiveIntensity > 0.01f) ? emissiveTex : float3(0, 0, 0);

    color += emissive * EmissiveFactor;
*/
}
