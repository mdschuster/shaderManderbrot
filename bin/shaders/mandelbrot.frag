#version 410

precision highp float;


// Input vertex attributes (from vertex shader)
in vec2 fragTexCoord;

out vec4 fragColor;

uniform vec2 u_resolution;
uniform vec2 u_realRange;
uniform vec2 u_imagRange;
uniform int u_maxIter;




vec3 hsv2rgb(vec3 hsv){
    //found this hsv2rgb online: https://github.com/raysan5/raylib/blob/master/examples/shaders/resources/shaders/glsl330/julia_set.fs
    vec4 K = vec4(1.0, 2.0 / 3.0, 1.0 / 3.0, 3.0);
    vec3 p = abs(fract(hsv.xxx + K.xyz) * 6.0 - K.www);
    return hsv.z * mix(K.xxx, clamp(p - K.xxx, 0.0, 1.0), hsv.y);
}



void main(){


    //another possibility
    //vec2 pos = vec2(gl_FragCoord.x, u_resolution.y - gl_FragCoord.y) - 0.5;
    //float x0=-2+fragTexCoord.x*3;
    //float y0=-1+fragTexCoord.y*2;

    float y0=u_imagRange.y+(fragTexCoord.y)*(u_imagRange.x-u_imagRange.y);
    float x0=u_realRange.y+(fragTexCoord.x)*(u_realRange.x-u_realRange.y);

    float x=0;
    float y=0;

    int iter=0;

    float sq=0;
    float temp;
    for(iter=0;iter<u_maxIter;iter++){

         temp=x*x-y*y+x0;
         y=2*x*y+y0;
         x=temp;

        sq=float(x*x+y*y);
        if(sq>4){
            break;
        }

    }
    vec2 z=vec2(x,y);

    float nsmooth = iter + 1 - log(log(float(sqrt(sq))))/log(2);

    //vec3 hsv=vec3(0.95 + 1 * nsmooth ,1.0,1.0);
    vec3 hsv=vec3(float(nsmooth)/float(u_maxIter),1.0,1.0);


    vec3 color=hsv2rgb(hsv);
    //vec3 color=vec3(float(iter)/u_maxIter); /grayscale

    fragColor=vec4(color,1.0);
}