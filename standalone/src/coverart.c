#include "coverart.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>

/* Priority order: the names media players and rippers actually
 * write, lowercase first (the PS3 filesystem is case-sensitive),
 * then the common capitalized variants. */
static const char *const coverart_names[]={
    "folder.jpg","folder.png","cover.jpg","cover.png",
    "front.jpg","front.png","album.jpg","album.png",
    "Folder.jpg","Folder.png","Cover.jpg","Cover.png",
    "Front.jpg","Front.png","Album.jpg","Album.png"
};
#define COVERART_NAME_COUNT (sizeof(coverart_names)/sizeof(coverart_names[0]))

int coverart_find(const char *folder,char *out,size_t out_size) {
    if(!folder || !*folder || !out || out_size<2) return -1;
    for(size_t i=0;i<COVERART_NAME_COUNT;i++) {
        if(snprintf(out,out_size,"%s/%s",folder,coverart_names[i])>=(int)out_size) continue;
        struct stat st;
        if(stat(out,&st)!=0 || !S_ISREG(st.st_mode)) continue;
        if(st.st_size<=0 || st.st_size>COVERART_MAX_BYTES) continue;
        return 0;
    }
    out[0]=0;
    return -1;
}
void coverart_cache_name(const char *folder,char *out,size_t out_size) {
    /* Same FNV-1a hash podcast.c uses for its cache names. */
    unsigned long h=2166136261UL;
    if(folder) for(const unsigned char *p=(const unsigned char*)folder;*p;p++) { h^=*p; h*=16777619UL; }
    snprintf(out,out_size,"artcache/%08lx.bmp",h&0xffffffffUL);
}
int coverart_cache_prune(const char *dir,long cap) {
    typedef struct { char name[256]; long size; long mtime; } Ent;
    if(!dir || cap<0) return 0;
    DIR *d=opendir(dir);
    if(!d) return 0;
    Ent *ents=NULL;
    size_t n=0,alloc=0;
    long total=0;
    struct dirent *de;
    while((de=readdir(d))!=NULL) {
        size_t len=strlen(de->d_name);
        if(len<5 || strcmp(de->d_name+len-4,".bmp")) continue;
        char path[1024];
        if(snprintf(path,sizeof(path),"%s/%s",dir,de->d_name)>=(int)sizeof(path)) continue;
        struct stat st;
        if(stat(path,&st)!=0 || !S_ISREG(st.st_mode)) continue;
        if(n>=alloc) {
            size_t na=alloc?alloc*2:32;
            Ent *ne=realloc(ents,na*sizeof(Ent));
            if(!ne) break;
            ents=ne; alloc=na;
        }
        snprintf(ents[n].name,sizeof(ents[n].name),"%s",de->d_name);
        ents[n].size=(long)st.st_size;
        ents[n].mtime=(long)st.st_mtime;
        total+=ents[n].size;
        n++;
    }
    closedir(d);
    int deleted=0;
    while(total>cap && n>0) {
        /* Oldest mtime wins eviction; ties go to the larger file. */
        size_t worst=0;
        for(size_t i=1;i<n;i++)
            if(ents[i].mtime<ents[worst].mtime ||
               (ents[i].mtime==ents[worst].mtime && ents[i].size>ents[worst].size)) worst=i;
        char path[1024];
        if(snprintf(path,sizeof(path),"%s/%s",dir,ents[worst].name)<(int)sizeof(path) && remove(path)==0) {
            total-=ents[worst].size;
            deleted++;
        }
        ents[worst]=ents[n-1];
        n--;
    }
    free(ents);
    return deleted;
}

#ifdef NEON_PS3
#include "stb_image.h"

/* Decode one artwork file into an ARGB8888 surface. The header
 * probe runs first so a lying header dies before stb_image
 * allocates for it (BrewStore's shots.c discipline). */
static SDL_Surface *coverart_decode(const char *path) {
    int w=0,h=0,comp=0;
    if(!stbi_info(path,&w,&h,&comp)) return NULL;
    if(w<=0 || h<=0 || w>COVERART_MAX_W || h>COVERART_MAX_H ||
       (long)w*(long)h>COVERART_MAX_PIXELS) return NULL;
    unsigned char *px=stbi_load(path,&w,&h,&comp,4);
    if(!px) return NULL;
    SDL_Surface *raw=SDL_CreateRGBSurfaceWithFormatFrom(px,w,h,32,w*4,SDL_PIXELFORMAT_RGBA32);
    if(!raw) { stbi_image_free(px); return NULL; }
    SDL_Surface *conv=SDL_ConvertSurfaceFormat(raw,SDL_PIXELFORMAT_ARGB8888,0);
    SDL_FreeSurface(raw);
    stbi_image_free(px);
    return conv;
}
SDL_Surface *coverart_load(const char *folder,const char *cache_bmp_path,const char *cache_dir) {
    if(!folder || !cache_bmp_path) return NULL;
    SDL_Surface *cached=SDL_LoadBMP(cache_bmp_path);
    if(cached) return cached;
    char src[1024];
    if(coverart_find(folder,src,sizeof(src))) return NULL;
    SDL_Surface *surf=coverart_decode(src);
    if(!surf) return NULL;
    /* Cache as BMP for the next play: write a temp sibling, then
     * move it over the final name - lv2 rename() never replaces an
     * existing file, so the final name is removed first (it cannot
     * exist: SDL_LoadBMP just failed on it - but a zero-byte stub
     * from an interrupted earlier save could, and removing it is
     * what makes the rename legal). */
    char tmp[1088];
    if(snprintf(tmp,sizeof(tmp),"%s.tmp",cache_bmp_path)<(int)sizeof(tmp) && !SDL_SaveBMP(surf,tmp)) {
        remove(cache_bmp_path);
        if(rename(tmp,cache_bmp_path)) remove(tmp);
        else if(cache_dir) coverart_cache_prune(cache_dir,COVERART_CACHE_CAP);
    }
    return surf;
}
#endif /* NEON_PS3 */
