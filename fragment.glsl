#version 330 core
struct PointLight {
vec3 position;
float constant;
float linear;
float quadratic;
vec3 ambient;
vec3 diffuse;
vec3 specular;
};
uniform PointLight pointLight;


struct SpotLight {
vec3 position;
vec3 direction;
float cutOff;
vec3 ambient;
vec3 diffuse;
vec3 specular;
};
uniform SpotLight spotLight;


vec3 ApplyLight(vec3 lightDir, vec3 ambientC, vec3 diffuseC, vec3 specularC)
{
vec3 norm = normalize(Normal);
vec3 viewDir = normalize(viewPos - FragPos);


float diff = max(dot(norm, lightDir),0.0);
vec3 reflectDir = reflect(-lightDir,norm);
float spec = pow(max(dot(viewDir,reflectDir),0.0),32.0);


vec3 result = vec3(0);
if(enableAmbient) result += ambientC;
if(enableDiffuse) result += diffuseC * diff;
if(enableSpecular) result += specularC * spec;
return result;
}


void main()
{
vec3 color = vec3(0.6,0.6,0.7);
vec3 result = vec3(0);


if(dirLightOn){
vec3 lightDir = normalize(-dirLight.direction);
result += ApplyLight(lightDir,dirLight.ambient,dirLight.diffuse,dirLight.specular);
}


if(pointLightOn){
vec3 lightDir = normalize(pointLight.position - FragPos);
float d = length(pointLight.position - FragPos);
float att = 1.0/(pointLight.constant + pointLight.linear*d + pointLight.quadratic*d*d);
result += ApplyLight(lightDir,pointLight.ambient,pointLight.diffuse,pointLight.specular)*att;
}


if(spotLightOn){
vec3 lightDir = normalize(spotLight.position - FragPos);
float theta = dot(lightDir, normalize(-spotLight.direction));
if(theta > spotLight.cutOff)
result += ApplyLight(lightDir,spotLight.ambient,spotLight.diffuse,spotLight.specular);
}


FragColor = vec4(result * color,1.0);
}