#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sources/SurfaceCopyRefresh.h"
typedef unsigned GLenum;typedef int GLint;typedef int GLsizei;
enum {GL_UNPACK_ROW_LENGTH=1,GL_UNPACK_ALIGNMENT=2,GL_UNPACK_SKIP_ROWS=3,GL_UNPACK_SKIP_PIXELS=4,
    GL_RED=0x1903,GL_RG=0x8227,GL_R8=0x8229,GL_RG8=0x822b,GL_HALF_FLOAT=0x140b,GL_RGBA16F=0x881a};
struct scu_native {void *surface;GLenum target;};
static GLint pixel_state[5]={0,17,8,3,4};static unsigned calls,subcalls;static uint32_t failure;
static uint8_t copied[512];
static void glGetIntegerv(unsigned name,GLint *out){assert(name>=1&&name<=4);*out=pixel_state[name];}
static void glPixelStorei(unsigned name,GLint value){assert(name>=1&&name<=4);pixel_state[name]=value;}
static void glTexImage2D(GLenum target,int level,GLint internal,GLsizei width,GLsizei height,int border,GLenum format,GLenum type,const void *data){
    assert(target==0xde1&&!level&&!border&&internal==(GLint)format&&format==0x190a&&type==0x1401&&width==256&&height==1);
    assert(pixel_state[1]==336&&pixel_state[2]==1&&!pixel_state[3]&&!pixel_state[4]);
    ++calls;if(!failure)memcpy(copied,data,512);
}
static void glTexSubImage2D(GLenum target,int level,int x,int y,GLsizei width,GLsizei height,GLenum format,GLenum type,const void *data){
    assert(target==0xde1&&!level&&!x&&!y&&format==0x190a&&type==0x1401&&width==256&&height==1);
    assert(pixel_state[1]==336&&pixel_state[2]==1&&!pixel_state[3]&&!pixel_state[4]);
    ++subcalls;if(!failure)memcpy(copied,data,512);
}
static uint32_t sgl_surface_error(void){return failure;}
#include "transfer-body.inc"
int main(void){
    uint8_t *data=malloc(512);assert(data);memset(data,0x53,512);
    struct scu_native context={NULL,0xde1};struct scu_shape shape={256,1,672,2,512,0x190a,0x1401,false,11,23};
    assert(!copy_transfer(&context,data,&shape,false)&&calls==1&&!memcmp(copied,data,512));
    assert(pixel_state[1]==17&&pixel_state[2]==8&&pixel_state[3]==3&&pixel_state[4]==4);
    memset(data,0x73,512);assert(!copy_transfer(&context,data,&shape,true)&&subcalls==1&&calls==1&&copied[0]==0x73);
    failure=0x502;memset(data,0x93,512);assert(copy_transfer(&context,data,&shape,false)==0x502&&calls==2&&copied[0]==0x73);
    assert(pixel_state[1]==17&&pixel_state[2]==8&&pixel_state[3]==3&&pixel_state[4]==4);
    free(data);puts("Actual production GL transfer body:512B/pitch672 snapshot read, exact unpack override/restore and native error preserved passed ASan/UBSan; host only");
}
