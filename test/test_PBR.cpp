#include <glm/glm.hpp>
#include <math.h>
#include <glm/gtc/constants.hpp>
class PBR{
    public:
        PBR() = default;
        float Specular(float D,float F,float G,glm::vec3 N,glm::vec3 V,glm::vec3 L){
            // parmeters:
            // D:Normal Distribution Function
            // F:Geometry Function
            // G: Fresnel Equation
            // N:Normal Vector
            // V:View Vector
            // L:Light Vector
            return (D*F*G)/(4.0*(glm::dot(N,V)*glm::dot(N,L)));
        }
        float Trowbridge_Reitz_GGX(glm::vec3 h,glm::vec3 n,float roughness){
            float a=roughness*roughness;
            float a2=a*a;
            float NdotH=glm::max(glm::dot(n,h),0.0f);
            float NdotH2=NdotH*NdotH;
            //使用标准库的pi
            return (a2)/(3.1415925f*glm::pow((NdotH2*(a2-1.0)+1.0),2));
        }
        //Fresnel Equation
        float Schlick_Fresnel(glm::vec3 h,glm::vec3 v,float F0){
            // h:Halfway Vector
            // v:View Vector
            // F0:Base Reflectivity
            float HdotV=glm::max(glm::dot(h,v),0.0f);
            return F0+(1.0f-F0)*glm::pow((1.0f-HdotV),5.0f);
        }
        //Geometry Function
        float Smith_Geometry(glm::vec3 n,glm::vec3 v,glm::vec3 l,float roughness){
            float NdotV=glm::max(glm::dot(n,v),0.0f);
            float NdotL=glm::max(glm::dot(n,l),0.0f);
            float r=roughness+1.0f;
            float k=(r*r)/8.0f;
            float G_V=NdotV/(NdotV*(1.0f-k)+k);
            float G_L=NdotL/(NdotL*(1.0f-k)+k);
            return G_V*G_L;
        }
};
