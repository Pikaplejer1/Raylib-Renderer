
#include "AllImports.h"

#include "main.h"
#include <string.h>




Vec3* vertices;
int** triangleIndices;
int innitialised;

int vertexCount;
int faceCount;

ProjectedVertex* projectedVertexToDraw = NULL;
Vec3* depthVertices = NULL;
int* rVal = NULL; 
int* gVal  = NULL;
int* bVal = NULL;
float* brightness = NULL;
Vec3* vNormal = NULL;
float* vBrighness = NULL;


int rotationEnabled=0;

void seedColour(){
    int r=255;
    int g=255;
    int b=255;
    for(int i=0; i<faceCount; i++){
        r = rand()%255+1;
        g = rand()%255+1;
        b = rand()%255+1;
        rVal[i] = r;
        gVal[i] = g;
        bVal[i] = b;
        
    }
}

void envSetup(){
    InitWindow(SCREEN_WIDTH,SCREEN_HEIGHT, "atari brakeout type shit ");
    SetTargetFPS(0);
    innitAllBuffers(); // innit frame buffer and z buffer 
    innitImg();
    srand(time(NULL)); 
    setTransformationToIdentity();
    globalVariablesInit();
}


int counter =0; 

void globalVariablesInit(){
    toLight = vec3_normalize(vec3_scalar(lightSource, -1.0f));
}

int loadFile(char* filename, obj** loaded){
    int result = getObjectFileFromName(filename, loaded);
    logger(INFO, "The file loaded with the result: %d", result);
    logger(INFO, "the value of the loaded obj face count is: %d", (*loaded)->faceCount);
    if(result==0) return 0;
    else return -1;
}

void readObjValues(obj* object){
    if(object==NULL) logger(WARNING, "the object pointer is null in readObjValues");
    faceCount= object->faceCount;
    logger(DEBUG, "face caount: %d", faceCount);
    vertexCount = object->vertexCount;
    vertices = object->vertices;
    triangleIndices = object->triangleIndices;
    logger(DEBUG, "this should run if all readobj vlues are correct");
}


int mallocTheVertices(){
    projectedVertexToDraw = malloc(vertexCount* sizeof(ProjectedVertex));
    if(projectedVertexToDraw == NULL )return -1;
    depthVertices = malloc(vertexCount*sizeof(Vec3));
    if(depthVertices == NULL )return -1;
    return 0;
}

int mallocTheColour(){
    rVal = malloc(faceCount*sizeof(int));
    if(rVal == NULL )return -1;
    gVal = malloc(faceCount*sizeof(int));
    if(gVal == NULL )return -1;
    bVal = malloc(faceCount*sizeof(int));
    if(bVal == NULL )return -1;

    brightness = malloc(faceCount*sizeof(float));
    if (brightness == NULL) return -1;
    return 0;
}

int mallocTheVNormal(){
    vNormal = malloc(vertexCount*sizeof(Vec3));
    if(vNormal == NULL) return -1;
    vBrighness = malloc(vertexCount*sizeof(Vec3));
    if(vBrighness == NULL) return -1;

    return 0;
}


Vec3 centreOfMass;
Mat4 translationToCentre;
Mat4 translationToOrigin;
Mat4 transformationMatrix;

void prepareCentreOfMass(){
    centreOfMass = getCentreMass(vertices, vertexCount);
}

void prepareRotationMatrix(){
    // Mat4 rotate_x = mat4_rotate_x(GetTime());
    // Mat4 rotate_y =mat4_rotate_y(GetTime()/2);
    // Mat4 rotate_z =mat4_rotate_z(GetTime()/3);
    
    transformationMatrix =  mat4_rotate_y(GetTime());
        // mat4_multiply(rotate_z,
        // mat4_multiply(rotate_y,rotate_x));
}
void prepareTranslationMatrices(){
    translationToCentre = mat4_translate(-centreOfMass.x, -centreOfMass.y, -centreOfMass.z);
    translationToOrigin = mat4_translate(centreOfMass.x, centreOfMass.y,centreOfMass.z);
}

void prepareMatrices(){
    
    prepareCentreOfMass();
    prepareRotationMatrix();
    prepareTranslationMatrices();
}

void setTransformationToIdentity(){
    transformationMatrix = mat4_identity();
    translationToCentre = mat4_identity();
    translationToOrigin = mat4_identity();
}

int getRandomColourValue(){
    int random =rand()%255+1;
    return random;
}


int main(int argc, char **argv){

    envSetup();
    
    obj* loaded = NULL;
    loadFile(".obj/utah_teapot.obj", &loaded);
    if(loaded==NULL) logger(DEBUG, "the loaded value is null");

    readObjValues(loaded);

    if(mallocTheVertices() != 0 ) logger(WARNING, "Malloc of vertices returned != 0!");
    if(mallocTheColour() !=0)  logger(WARNING, "Malloc of colours returned != 0!");
    if(mallocTheVNormal() !=0)  logger(WARNING, "Malloc of VNormal returned != 0!");
    
    seedColour();
    
    Mat4 modelScale = mat4_scale(100, 100, 100);
    Mat4 translate = mat4_translate(0,100,600);


    int frames=0;
    float accumulatedMs=0;
    while(!WindowShouldClose()){
        double t0 = GetTime();
        transformationMatrix = mat4_multiply(  
        mat4_rotate_y(GetTime()), mat4_rotate_x(1.4));

        // if (rotationEnabled) prepareRotationMatrix();
        for(int i=0; i<vertexCount; i++){

            centreOfMass= getCentreMass(vertices, vertexCount);
            Vec4 v4 = vec3_to_vec4(vertices[i]);
            v4 = mat4_mul_vec4(translationToCentre, v4);
            v4 = mat4_mul_vec4(modelScale, v4);
            v4 = mat4_mul_vec4(transformationMatrix, v4);
            v4 = mat4_mul_vec4(translate, v4);

            Vec3 v3 = vec4_to_vec3(v4);

            projectedVertexToDraw[i] = project(v3,80);
            depthVertices[i] = v3;
        }

        memset(vNormal, 0, vertexCount * sizeof(Vec3));

        for(int i=0; i<faceCount;i++){
            int i0 = triangleIndices[i][0];
            int i1 = triangleIndices[i][1];
            int i2 = triangleIndices[i][2];

            Vec3 n = getNormalVec3(depthVertices[i0],depthVertices[i1],depthVertices[i2]);

            vNormal[i0] = vec3_add(vNormal[i0], n);
            vNormal[i1] = vec3_add(vNormal[i1], n);

            vNormal[i2] = vec3_add(vNormal[i2], n);


            
            
        }
        
        for(int v=0; v<vertexCount;v++){
            Vec3 n = vec3_normalize(vNormal[v]);
            float diffuse = vec3_dot(n, toLight);
            if (diffuse<=0) diffuse = 0;

            projectedVertexToDraw[v].brightness = ambient + (1.0f - ambient) * diffuse;
            projectedVertexToDraw[v].normal = n;
            projectedVertexToDraw[v].viewPos = depthVertices[v];
        }
        

        for(int i=0; i<faceCount;i++){
            // logger(DEBUG, "The indices of the triangles are as follows{%036480304375190d, %d, %d}", triangleIndices[i][0], triangleIndices[i][1],triangleIndices[i][2]);
            // if(i<vertexCount)
            //     logger_vec2(DEBUG, "the values are as follows: %f, %f", projectedVertexToDraw[i].point);
            Vec3 A, B, C;
            int i0 = triangleIndices[i][0];
            int i1 = triangleIndices[i][1];
            int i2 = triangleIndices[i][2];
            A = depthVertices[i0];
            B = depthVertices[i1];
            C = depthVertices[i2];

            float facingValue = getFacing(A,B,C);




            // logger(DEBUG, "the vlue of the colours are : r: %f, g: %f, b:%f", rValf,gValf,bValf);
            if(facingValue>=0)
                drawFace(projectedVertexToDraw,triangleIndices[i],(Color){70, 130, 180, 255});
            
            
        }
        double t1 = GetTime();
        rlDrawingAPI();
        accumulatedMs += (t1 - t0) * 1000.0;
        frames++;
        if (frames == 120) {
            logger(INFO, "avg %f ms/frame", accumulatedMs / frames);
            accumulatedMs = 0.0;  frames = 0;
        }
    }

}