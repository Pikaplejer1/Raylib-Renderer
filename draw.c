#include <math.h>
#include <stdlib.h>
#include <stdio.h>

#include "global.h"
#include "util.h"
#include "draw.h"
#include "mathD.h"
#include "logger.h"


void drawLineH(Vec2 a, Vec2 b, Color c){
    int x0 = a.x;
    int y0= a.y;
    int x1=b.x;
    int y1=b.y;
    if (x0>x1){
        swapInt(&x0,&x1);
        swapInt(&y0,&y1);
    }
    int dx = x1-x0;
    int dy = y1-y0;

    int dir = (dy<0) ? -1 : 1;
    dy *=dir;
    if(dx!=0){
        int y= y0;
        int p =2*dy - dx;
        for (int i=0; i<dx;i++){
            writePixel((Vec2){x0+i, y}, c);
            if(p>=0){
                y+=dir;
                p = p-2*dx;
            }
            p = p+2*dy;
        }
    }
}

void drawLineV(Vec2 a, Vec2 b, Color c){
    int x0 = a.x;
    int y0= a.y;
    int x1=b.x;
    int y1=b.y;
    if (y0>y1){
        swapInt(&x0,&x1);
        swapInt(&y0,&y1);
    }
    int dx = x1-x0;
    int dy = y1-y0;

    int dir = (dx<0) ? -1 : 1;
    dx *=dir;
    if(dy!=0){
        int x= x0;
        int p =2*dx - dy;
        for (int i=0; i<dy;i++){
            writePixel((Vec2){x, y0+i}, c);
            if(p>=0){
                x+=dir;
                p = p-2*dy;
            }
            p = p+2*dx;
        }
    }
}

void drawLine(Vec2 a, Vec2 b, Color c){
    int x0 = a.x;
    int y0= a.y;
    int x1=b.x;
    int y1=b.y;
    int absX = abs(x1-x0);
    int absY = abs(y1-y0);
    if(absX>absY){
        drawLineH(a,b, c);
    } else
        drawLineV(a,b, c);
}

void createGradientTest(Color c1, Color c2){
    double nR, nG, nB;
    for(int i=0;i<SCREEN_HEIGHT;i++){
        for(int j=0; j<SCREEN_WIDTH;j++){
            double step = (((double)(j+i))/2)/(SCREEN_WIDTH-1);
            
            nR = (1-step)*c1.r + step*c2.r;
            nG = (1-step)*c1.g + step*c2.g;
            nB = (1-step)*c1.b + step*c2.b;
            framebuffer[i*SCREEN_WIDTH+j] = (Color){nR,nG,nB,255};

        }
    }
}
void createColorCycleTest(){
    double dt = GetTime();
    float r= sin(dt)*127.5 +127.5;
    float g= sin(dt*2)*127.5 + 127.5;
    float b= sin(dt*4)* 127.5+127.5;
    for(int i=0; i<SCREEN_HEIGHT; i++){ 
        for(int j=0;j<SCREEN_WIDTH; j++){
            framebuffer[i*SCREEN_WIDTH+j] = (Color) {
                r,g,b,255
            };
        }
    }
}

void createPolarSphere(){
    int r= SCREEN_HEIGHT/2;
    int x0 = SCREEN_HEIGHT/2;
    int y0=SCREEN_HEIGHT/2;
    Vec2 centre = {SCREEN_WIDTH/2, SCREEN_HEIGHT/2};

    Color c = getCircularColor();
        for (int theta=0; theta<360;theta++){
            // printf("this work\n");
            float deg = theta*(PI/180);
            int y = round(r*sin(deg));
            int x = round( r*cos(deg));
            x+=SCREEN_WIDTH/2;
            y+= SCREEN_HEIGHT/2;
            Vec2 endpoint = {x,y};
            // printf("%d,%d,%d,%d\n",x0,y0,x,y);s
            // printf("theta: %d\n", theta); 
            drawLine(centre, endpoint, c);
        }
}


void writeDepthPixel(Vec2 a, float z, Color c){
    if(a.x < 0 || a.x >= SCREEN_WIDTH || a.y < 0 || a.y >= SCREEN_HEIGHT) return;

    int x=a.x;
    int y=a.y;
    int index = y*SCREEN_WIDTH + x;

    if(z<zBuffer[index]){
        zBuffer[index] = z;
        framebuffer[index] = c;
    }
}

void writePixel(Vec2 a, Color c){
    if(a.x < 0 || a.x >= SCREEN_WIDTH || a.y < 0 || a.y >= SCREEN_HEIGHT) return;

    int x=a.x;
    int y=a.y;
    framebuffer[y*SCREEN_WIDTH + x] = c;
}

void writeThickPixel(Vec2 a, int thickness, Color c){
    if(a.x < 0 || a.x >= SCREEN_WIDTH || a.y < 0 || a.y >= SCREEN_HEIGHT) return;
    thickness=(int) (thickness/2);
    int x=a.x;
    int y=a.y;
    for(int i=-thickness;i<thickness; i++){
        for(int j=-thickness; j<thickness; j++){
            int drawX = a.x + i;
            int drawY = a.y +j;
            if(drawX<0 || drawY<0 || drawX>=SCREEN_WIDTH || drawY >= SCREEN_HEIGHT) break;
            framebuffer[drawY*SCREEN_WIDTH + drawX] = c;
        }
    }
}


void drawTriangle(Vec2 A, Vec2 B, Vec2 C, Color col){
    // from A to B
    drawLine(A,B, col);
    // from A to C
    drawLine (A,C, col);
    //from B to C
    drawLine(C,B,col);
}


void drawFilledTriangle(ProjectedVertex APoint, ProjectedVertex BPoint, ProjectedVertex CPoint, Color outlineCol, Color fillCol){
    
    Vec2 A = APoint.point;
    Vec2 B = BPoint.point;
    Vec2 C = CPoint.point;

    float AinvZ = 1.0f/APoint.depth;
    float BinvZ = 1.0f/BPoint.depth;
    float CinvZ = 1.0f/CPoint.depth;

    float Ab = APoint.brightness;
    float Bb = BPoint.brightness;
    float Cb = CPoint.brightness;

    Vec3 AnZ = vec3_scalar(APoint.normal,  AinvZ);
    Vec3 BnZ = vec3_scalar(BPoint.normal,  BinvZ);
    Vec3 CnZ = vec3_scalar(CPoint.normal,  CinvZ);

    Vec3 ApZ = vec3_scalar(APoint.viewPos, AinvZ);
    Vec3 BpZ = vec3_scalar(BPoint.viewPos, BinvZ);
    Vec3 CpZ = vec3_scalar(CPoint.viewPos, CinvZ);
        



    if (A.y > B.y) { 
        Vec2 tmp=A; A=B; B=tmp;
        float ftmp=AinvZ; AinvZ=BinvZ; BinvZ=ftmp;
        float tmpB = Ab; Ab = Bb; Bb=tmpB;
        Vec3 tmpNZ = AnZ; AnZ = BnZ; BnZ = tmpNZ;
        Vec3 temPZ = ApZ; ApZ = BpZ; BpZ = temPZ;
    }
    if (B.y > C.y) { 
        Vec2 tmp=B; B=C; C=tmp; 
        float ftmp=BinvZ; BinvZ=CinvZ; CinvZ=ftmp;
        float tmpB=Bb; Bb= Cb; Cb=tmpB;
        Vec3 tmpNZ = BnZ; BnZ = CnZ; CnZ = tmpNZ;
        Vec3 tmpPZ = BpZ; BpZ = CpZ; CpZ = tmpPZ;
    }
    if (A.y > B.y) { 
        Vec2 tmp=A; A=B; B=tmp; 
        float ftmp=AinvZ; AinvZ=BinvZ; BinvZ=ftmp;
        float tmpB=Ab; Ab=Bb; Bb=tmpB;
        Vec3 tmpNZ = AnZ; AnZ = BnZ; BnZ = tmpNZ;
        Vec3 tmpPZ = ApZ; ApZ = BpZ; BpZ = tmpPZ;
    }

    int y0 = ceilf(A.y);
    int y1 = ceilf(B.y);
    int y2 = ceilf(C.y);

    // góra: krótka krawędź A->B, długa krawędź A->C
    for (int y = y0; y < y1; y++) {
        float tAC = (C.y - A.y != 0) ? (y - A.y) / (C.y - A.y) : 0;
        float tAB = (B.y - A.y != 0) ? (y - A.y) / (B.y - A.y) : 0;

        if(tAC < 0.0f) tAC = 0.0f; if(tAC > 1.0f) tAC = 1.0f;
        if(tAB < 0.0f) tAB = 0.0f; if(tAB > 1.0f) tAB = 1.0f;

        float xAC = A.x + tAC * (C.x - A.x);
        float xAB = A.x + tAB * (B.x - A.x);

        float zAC = AinvZ + tAC * (CinvZ - AinvZ);
        float zAB = AinvZ + tAB * (BinvZ - AinvZ);

        float bAC =Ab+tAC*(Cb-Ab);
        float bAB =Ab+tAB*(Bb-Ab);

        Vec3 nAC = vec3_lerp(AnZ,CnZ,tAC);
        Vec3 nAB = vec3_lerp(AnZ,BnZ,tAB);

        Vec3 pAC = vec3_lerp(ApZ, CpZ,tAC);
        Vec3 pAB = vec3_lerp(ApZ,BpZ, tAB);


        float xStart, invZStart, xEnd, invZEnd;
        float bStart, bEnd;
        Vec3 nStart, nEnd;
        Vec3 pStart, pEnd;
        if (xAC < xAB) {
            xStart = xAC; invZStart = zAC;
            xEnd   = xAB; invZEnd   = zAB;

            bStart = bAC;
            bEnd = bAB;

            nStart = nAC;
            nEnd = nAB;

            pStart = pAC;
            pEnd = pAB;

        } else {
            xStart = xAB; invZStart = zAB;
            xEnd   = xAC; invZEnd   = zAC;
            bStart = bAB;
            bEnd = bAC;

            nStart = nAB;
            nEnd = nAC;

            pStart = pAB;
            pEnd =  pAC;

        }

        int xStartInt = ceilf(xStart);
        int xEndInt = floorf(xEnd);
        
        for (int x = xStartInt; x <= xEndInt; x++) {
            float t = (xEnd - xStart != 0 ) ? (x - xStart) / (xEnd - xStart) : 0;

            if(t < 0.0f) t = 0.0f; 
            if(t > 1.0f) t = 1.0f;
            
            
            float invZ = invZStart + t * (invZEnd - invZStart);
            float z = 1.0f/invZ;

            Vec3 nz = vec3_lerp(nStart, nEnd, t);
            Vec3 N = vec3_normalize( vec3_scalar(nz, 1/invZ));
            Vec3 P = vec3_scalar(vec3_lerp(pStart, pEnd, t), 1/invZ);


            

            float diffuse = MAX(0,vec3_dot(N, toLight));
            float brighntess = ambient +(1-ambient)*diffuse;
            if(brighntess<0) brighntess=0; if(brighntess>1) brighntess=1;


            Vec3 V = vec3_normalize(vec3_minus(cameraPos,P));
            float ndl = vec3_dot(N,toLight);
            Vec3 R =vec3_minus(vec3_scalar(N,2*ndl),toLight);

            float rv = MAX(0,vec3_dot(R,V));
            float spec = (rv>0.7f)?powf(rv,shininess):0;



            float r = fillCol.r * brighntess + 255.0f * ks * spec;
            float g = fillCol.g * brighntess + 255.0f * ks * spec;
            float b = fillCol.b * brighntess + 255.0f * ks * spec;
            


            Color px = (Color){r *brighntess, g *brighntess,b*brighntess, 255};
            // Color px = fillCol;
            writeDepthPixel((Vec2){x,y}, z, px);
        }
    }

    // dół: krótka krawędź B->C, długa krawędź A->C
    for (int y = y1; y < y2; y++) {
        float tAC = (C.y - A.y != 0) ? (y - A.y) / (C.y - A.y) : 0;
        float tBC = (C.y - B.y != 0) ? (y - B.y) / (C.y - B.y) : 0;

        if(tAC < 0.0f) tAC = 0.0f; if(tAC > 1.0f) tAC = 1.0f;
        if(tBC < 0.0f) tBC = 0.0f; if(tBC > 1.0f) tBC = 1.0f;

        float xAC = A.x + tAC * (C.x - A.x);
        float xBC = B.x + tBC * (C.x - B.x);

        float zAC = AinvZ + tAC * (CinvZ - AinvZ);
        float zBC = BinvZ + tBC * (CinvZ - BinvZ);

        /* float bAC = Ab + tAC * (Cb - Ab);
        float bAB = Ab + tAB * (Bb - Ab);*/

        float bAC = Ab+tAC*(Cb-Ab);
        float bBC = Bb+tBC*(Cb-Bb);

        Vec3 nAC = vec3_lerp(AnZ, CnZ, tAC);
        Vec3 nBC = vec3_lerp(BnZ, CnZ, tBC);

        Vec3 pAC = vec3_lerp(ApZ, CpZ, tAC);
        Vec3 pBC = vec3_lerp(BpZ, CpZ, tBC);

        
        float xStart, invZStart, xEnd, invZEnd;
        float bStart, bEnd;

        Vec3 nStart, nEnd;
        Vec3 pStart, pEnd;

        if (xAC < xBC) {
            xStart = xAC; invZStart = zAC;
            xEnd   = xBC; invZEnd   = zBC;
            bStart = bAC;
            bEnd= bBC;

            nStart = nAC;
            nEnd = nBC;

            pStart = pAC;
            pEnd = pBC;



        } else {
            xStart = xBC; invZStart = zBC;
            xEnd   = xAC; invZEnd   = zAC;
            bStart = bBC;
            bEnd = bAC;

            nStart =nBC;
            nEnd = nAC;

            pStart = pBC;
            pEnd = pAC;
        }
        
        int xStartInt = ceilf(xStart);
        int xEndInt = floorf(xEnd);
        
        for (int x = xStartInt; x <= xEndInt; x++) {
            float t = (xEnd - xStart != 0 ) ? (x - xStart) / (xEnd - xStart) : 0;

            if(t < 0.0f) t = 0.0f; 
            if(t > 1.0f) t = 1.0f;
            
            float invZ = invZStart + t * (invZEnd - invZStart);
            float z = 1.0f/invZ;


            
            Vec3 nz = vec3_lerp(nStart, nEnd, t);
            Vec3 N = vec3_normalize( vec3_scalar(nz, 1/invZ));
            Vec3 P = vec3_scalar(vec3_lerp(pStart, pEnd, t), 1/invZ);



            float diffuse = MAX(0,vec3_dot(N, toLight));
            float brighntess = ambient +(1-ambient)*diffuse;
            if(brighntess<0) brighntess=0; if(brighntess>1) brighntess=1;

            Vec3 V = vec3_normalize(vec3_minus(cameraPos,P));
            float ndl = vec3_dot(N,toLight);
            Vec3 R =vec3_minus(vec3_scalar(N,2*ndl),toLight);
            float spec = (diffuse>0) ? powf(MAX(0,vec3_dot(R,V)),shininess): 0;
            float r = fillCol.r * brighntess + 255.0f * ks * spec;
            float g = fillCol.g * brighntess + 255.0f * ks * spec;
            float b = fillCol.b * brighntess + 255.0f * ks * spec;



            Color px = (Color){r *brighntess, g *brighntess,b*brighntess, 255};
            // Color px = fillCol;
            writeDepthPixel((Vec2){x,y}, z, px);
        }
    }
}


    // float lambda_A;
    // float lambda_B;
    // float lambda_C;
    
    // for(int i=highestY;i<lowestY;i++){
    //     for(int j=lowestX;j<highestX;j++){
    //         // printf("i:%d j:%d \n",i,j);
    //         //y -> i; x -> j
    //         Vec2 r ={j,i};
    //         getBaricentric(A,B,C,r,&lambda_A, &lambda_B, &lambda_C);
    //         // printf("LambdaA:%5f ;LambdaB:%5f ;LambdaC:%5f\n ", lambda_A,lambda_B,lambda_C);
           
    //         if(
    //             (lambda_A >=0 && lambda_A <=1)  &&
    //             (lambda_B>=0 && lambda_B<=1)    &&
    //             (lambda_C>=0 && lambda_C<=1)){
    //             writePixel((Vec2){j,i},fillCol);
    //         }
    //     }
    // }




void drawFace(ProjectedVertex *pointsToDraw, int *face, Color c){
    ProjectedVertex A,B,C;

    A= pointsToDraw[face[0]];
    B= pointsToDraw[face[1]];
    C= pointsToDraw[face[2]];

    drawFilledTriangle(A,B,C, TRANSPARENT,c);
}
