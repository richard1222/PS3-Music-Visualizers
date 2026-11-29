#define _DEFAULT_SOURCE   /* mkdtemp under -std=c99 */
#include "coverart.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <utime.h>
static int failures;
#define CHECK(cond) do{ if(!(cond)){ printf("FAIL %s:%d: %s\n",__FILE__,__LINE__,#cond); failures++; } }while(0)
static void write_file(const char *path,long bytes,long mtime) {
    FILE *f=fopen(path,"wb");
    if(!f) return;
    for(long i=0;i<bytes;i++) fputc('x',f);
    fclose(f);
    if(mtime) { struct utimbuf u; u.actime=mtime; u.modtime=mtime; utime(path,&u); }
}
int main(void) {
    char dir[]="/tmp/nl-coverart-test-XXXXXX";
    if(!mkdtemp(dir)) { printf("test_coverart: mkdtemp failed\n"); return 1; }
    char path[1024],out[1024];
    /* Empty folder: no art. */
    CHECK(coverart_find(dir,out,sizeof(out))!=0);
    /* folder.jpg wins over cover.jpg (priority order). */
    snprintf(path,sizeof(path),"%s/cover.jpg",dir); write_file(path,100,0);
    snprintf(path,sizeof(path),"%s/folder.jpg",dir); write_file(path,100,0);
    CHECK(coverart_find(dir,out,sizeof(out))==0);
    CHECK(strstr(out,"folder.jpg")!=NULL);
    /* An over-cap folder.jpg is skipped for a valid cover.png. */
    snprintf(path,sizeof(path),"%s/folder.jpg",dir); write_file(path,COVERART_MAX_BYTES+1,0);
    snprintf(path,sizeof(path),"%s/cover.jpg",dir); remove(path);
    snprintf(path,sizeof(path),"%s/cover.png",dir); write_file(path,50,0);
    CHECK(coverart_find(dir,out,sizeof(out))==0);
    CHECK(strstr(out,"cover.png")!=NULL);
    /* A zero-byte file is not art. */
    snprintf(path,sizeof(path),"%s/folder.jpg",dir); remove(path);
    snprintf(path,sizeof(path),"%s/cover.png",dir); remove(path);
    snprintf(path,sizeof(path),"%s/cover.jpg",dir); remove(path);
    snprintf(path,sizeof(path),"%s/front.jpg",dir); write_file(path,0,0);
    CHECK(coverart_find(dir,out,sizeof(out))!=0);
    /* Bad inputs. */
    CHECK(coverart_find(NULL,out,sizeof(out))!=0);
    CHECK(coverart_find("",out,sizeof(out))!=0);
    CHECK(coverart_find(dir,NULL,0)!=0);
    /* Cache names: stable, folder-specific, .bmp under artcache. */
    char a[64],b[64],c[64];
    coverart_cache_name("/dev_hdd0/music/Album A",a,sizeof(a));
    coverart_cache_name("/dev_hdd0/music/Album A",b,sizeof(b));
    coverart_cache_name("/dev_hdd0/music/Album B",c,sizeof(c));
    CHECK(!strcmp(a,b));
    CHECK(strcmp(a,c)!=0);
    CHECK(strncmp(a,"artcache/",9)==0);
    CHECK(strstr(a,".bmp")!=NULL);
    /* Prune: three BMPs (300+300+300) with rising mtimes, cap 500
     * deletes the two oldest; non-BMP files are never touched. */
    char cdir[]="/tmp/nl-coverart-cache-XXXXXX";
    if(!mkdtemp(cdir)) { printf("test_coverart: mkdtemp failed\n"); return 1; }
    snprintf(path,sizeof(path),"%s/one.bmp",cdir); write_file(path,300,1000000);
    snprintf(path,sizeof(path),"%s/two.bmp",cdir); write_file(path,300,2000000);
    snprintf(path,sizeof(path),"%s/three.bmp",cdir); write_file(path,300,3000000);
    snprintf(path,sizeof(path),"%s/keep.txt",cdir); write_file(path,5000,500000);
    int deleted=coverart_cache_prune(cdir,500);
    CHECK(deleted==2);
    struct stat st;
    snprintf(path,sizeof(path),"%s/one.bmp",cdir); CHECK(stat(path,&st)!=0);
    snprintf(path,sizeof(path),"%s/two.bmp",cdir); CHECK(stat(path,&st)!=0);
    snprintf(path,sizeof(path),"%s/three.bmp",cdir); CHECK(stat(path,&st)==0);
    snprintf(path,sizeof(path),"%s/keep.txt",cdir); CHECK(stat(path,&st)==0);
    /* Already under cap: nothing deleted. Missing dir: no-op. */
    CHECK(coverart_cache_prune(cdir,100000)==0);
    CHECK(coverart_cache_prune("/tmp/nl-coverart-no-such-dir",10)==0);
    CHECK(coverart_cache_prune(NULL,10)==0);
    if(failures) { printf("test_coverart: %d FAILURES\n",failures); return 1; }
    printf("test_coverart: all checks passed\n");
    return 0;
}
