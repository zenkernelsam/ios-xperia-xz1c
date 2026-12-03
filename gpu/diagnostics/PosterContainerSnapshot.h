/* SPDX-License-Identifier: BSD-2-Clause
 * Read only MCM metadata across all 4 roots and bounded PosterBoard config/index metadata. */
#pragma once
#include "PosterConfigSnapshot.h"

enum {
    PCON_ROOTS=4, PCON_ENTRIES=1024, PCON_FILES=1024, PCON_TOTAL_BYTES=1048576,
    PCON_INNER_ROOTS_MAX=4, PCON_INNER_DEPTH=10, PCON_INNER_ENTRIES=512,
    PCON_INNER_FILES=64, PCON_INNER_TOTAL_BYTES=262144
};
struct SweetPosterContainerSummary {
    unsigned roots,opened,examined,files,bytes,skipped,errors;int result;
    unsigned inner_roots,inner_entries,inner_files,inner_bytes,inner_skipped,inner_errors,inner_truncated;
};
static inline bool pcon_plist_signature(const unsigned char *p,size_t n)
{
    if(n>=8 && !memcmp(p,"bplist00",8))return true;
    size_t at=0;while(at<n && (p[at]==' ' || p[at]=='\n' || p[at]=='\r' || p[at]=='\t'))++at;
    return (n-at>=5 && !memcmp(p+at,"<?xml",5)) || (n-at>=6 && !memcmp(p+at,"<plist",6));
}
static inline bool pcon_contains_bytes(const unsigned char *hay,size_t hay_len,const unsigned char *needle,size_t needle_len)
{
    if(!needle_len || hay_len<needle_len)return false;
    for(size_t i=0;i+needle_len<=hay_len;++i)
        if(hay[i]==needle[0] && !memcmp(hay+i,needle,needle_len))return true;
    return false;
}
static inline bool pcon_is_posterboard_metadata(const unsigned char *p,size_t n)
{
    static const unsigned char key[]="MCMMetadataIdentifier";
    if(!pcon_contains_bytes(p,n,key,sizeof(key)-1))return false;
    if(n>=8 && !memcmp(p,"bplist00",8)){
        static const unsigned char bval[]="\x5f\x10\x15""com.apple.PosterBoard";
        return pcon_contains_bytes(p,n,bval,sizeof(bval)-1);
    }
    static const unsigned char xval[]=">com.apple.PosterBoard<";
    return pcon_contains_bytes(p,n,xval,sizeof(xval)-1);
}
static inline bool pcon_skip_inner_dir(const char *name)
{
    return !strcmp(name,"Caches") || !strcmp(name,"tmp");
}
static inline bool pcon_skip_inner_file(const char *name)
{
    if(pcfg_image_name(name))return true;
    const char *suffix=strrchr(name,'.');if(!suffix)return false;
    return !strcasecmp(suffix,".ktx") || !strcasecmp(suffix,".astc") || !strcasecmp(suffix,".webp") ||
        !strcasecmp(suffix,".tiff") || !strcasecmp(suffix,".bmp") || !strcasecmp(suffix,".mov") ||
        !strcasecmp(suffix,".mp4") || !strcasecmp(suffix,".db") || !strcasecmp(suffix,".sqlite") ||
        !strcasecmp(suffix,".sqlite-wal") || !strcasecmp(suffix,".sqlite-shm") ||
        !strcasecmp(suffix,".bin") || !strcasecmp(suffix,".cache") || !strcasecmp(suffix,".raw");
}
static inline void pcon_ranges(SweetPosterConfigLog log,SweetPosterConfigPause pause,
    const char *kind,unsigned id,const unsigned char *bytes,size_t length)
{
    for(size_t at=0;at<length;at+=PCFG_CHUNK){
        size_t n=length-at;if(n>PCFG_CHUNK)n=PCFG_CHUNK;
        char hex[PCFG_CHUNK*2+1];pcfg_hex(bytes+at,n,hex);
        log("SWEET PCON %s id=%u offset=%zu bytes=%zu hex=%s",kind,id,at,n,hex);
        if(pause)pause();
    }
}
static inline void pcon_walk_inner(struct SweetPosterContainerSummary *s,
    struct SweetPosterConfigCapture *reader,int fd,const char *path,unsigned root,unsigned depth)
{
    DIR *dir=fdopendir(fd);
    if(!dir){int error=errno;close(fd);++s->inner_errors;
        reader->log("SWEET PCON INNERWALK root=%u result=%d",root,-error);return;}
    for(;;){
        errno=0;struct dirent *entry=readdir(dir);
        if(!entry){if(errno){++s->inner_errors;
            reader->log("SWEET PCON INNERWALK root=%u result=%d",root,-errno);}break;}
        const char *name=entry->d_name;if(!strcmp(name,".") || !strcmp(name,".."))continue;
        if(depth==0 && !strcmp(name,".com.apple.mobile_container_manager.metadata.plist"))continue;
        if(s->inner_entries>=PCON_INNER_ENTRIES){s->inner_truncated=1;++s->inner_skipped;break;}
        char full[PCFG_PATH];int length=snprintf(full,sizeof(full),"%s/%s",path,name);
        if(length<=0 || (size_t)length>=sizeof(full)){
            ++s->inner_errors;reader->log("SWEET PCON INNERWALK root=%u result=%d",root,-ENAMETOOLONG);continue;}
        unsigned id=++s->inner_entries;
        struct stat st;int result=fstatat(dirfd(dir),name,&st,AT_SYMLINK_NOFOLLOW)?-errno:0;
        char kind=result?'E':S_ISDIR(st.st_mode)?'D':S_ISREG(st.st_mode)?'F':S_ISLNK(st.st_mode)?'L':'O';
        reader->log("SWEET PCON INNERENTRY id=%u root=%u depth=%u kind=%c path_bytes=%d size=%lld result=%d",
            id,root,depth,kind,length,result?0:(long long)st.st_size,result);
        pcon_ranges(reader->log,reader->pause,"INNERPATH",id,(const unsigned char *)full,(size_t)length);
        if(result){++s->inner_errors;
            reader->log("SWEET PCON INNEREND id=%u result=%d captured=0 bytes=0",id,result);continue;}
        if(kind=='D'){
            reader->log("SWEET PCON INNEREND id=%u result=0 captured=0 bytes=0",id);
            if(depth<PCON_INNER_DEPTH && !pcon_skip_inner_dir(name)){
                int child=openat(dirfd(dir),name,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
                if(child<0){++s->inner_errors;reader->log("SWEET PCON INNERWALK root=%u result=%d",root,-errno);}
                else{
                    struct stat current;
                    if(fstat(child,&current) || !pcfg_same_stat(&st,&current)){
                        close(child);++s->inner_errors;reader->log("SWEET PCON INNERWALK root=%u result=%d",root,-ESTALE);}
                    else pcon_walk_inner(s,reader,child,full,root,depth+1);
                }
            }else{
                ++s->inner_skipped;
                if(depth>=PCON_INNER_DEPTH)s->inner_truncated=1;
            }
        }else if(kind=='F' && !pcon_skip_inner_file(name) && st.st_size>0 && st.st_size<=PCFG_FILE_BYTES){
            if(s->inner_files<PCON_INNER_FILES && (uint64_t)st.st_size<=PCON_INNER_TOTAL_BYTES-s->inner_bytes){
                size_t bytes=0;result=pcfg_read_file(reader,dirfd(dir),name,&st,&bytes);
                bool captured=!result && pcfg_metadata(reader->buffer,bytes);
                if(captured){
                    unsigned char digest[32];char hex[65];sweet_cache_digest(reader->buffer,bytes,digest);pcfg_hex(digest,32,hex);
                    reader->log("SWEET PCON INNERFILE id=%u bytes=%zu sha256=%s stable=1",id,bytes,hex);
                    pcon_ranges(reader->log,reader->pause,"INNERDATA",id,reader->buffer,bytes);
                    ++s->inner_files;s->inner_bytes+=(unsigned)bytes;
                }else if(result<0)++s->inner_errors;else ++s->inner_skipped;
                reader->log("SWEET PCON INNEREND id=%u result=%d captured=%u bytes=%zu",id,result,captured,captured?bytes:0);
            }else{
                s->inner_truncated=1;++s->inner_skipped;
                reader->log("SWEET PCON INNEREND id=%u result=0 captured=0 bytes=0",id);
            }
        }else{
            ++s->inner_skipped;
            reader->log("SWEET PCON INNEREND id=%u result=0 captured=0 bytes=0",id);
        }
    }
    closedir(dir);
}
static inline struct SweetPosterContainerSummary sweet_poster_container_snapshot_at(
    const char *const *roots,size_t count,SweetPosterConfigLog log,SweetPosterConfigPause pause)
{
    int incoming=errno;struct SweetPosterContainerSummary s={0};
    struct SweetPosterConfigCapture reader={0};reader.log=log;reader.pause=pause;
    char poster_paths[PCON_INNER_ROOTS_MAX][PCFG_PATH];unsigned poster_ids[PCON_INNER_ROOTS_MAX];unsigned poster_count=0;
    if(!roots || !log || count!=PCON_ROOTS){s.result=-EINVAL;errno=incoming;return s;}
    for(size_t i=0;i<count;++i)if(!roots[i] || roots[i][0]!='/' || strlen(roots[i])>=PCFG_PATH){
        s.result=-EINVAL;errno=incoming;return s;}
    s.roots=(unsigned)count;reader.buffer=malloc(PCFG_FILE_BYTES);
    if(!reader.buffer)s.result=-ENOMEM;
    log("SWEET PCON BEGIN revision=3 roots=4 max_entries=1024 max_files=1024 max_bytes=1048576 inner_max_entries=512 inner_max_files=64 inner_max_bytes=262144 inner_max_depth=10 read_only=1");
    for(unsigned root=0;root<count;++root){
        int fd=s.result?-1:pcfg_open_root(roots[root]);int error=s.result?-s.result:fd<0?errno:0;
        log("SWEET PCON ROOT index=%u path_bytes=%zu result=%d",root,strlen(roots[root]),-error);
        pcon_ranges(log,pause,"ROOTPATH",root,(const unsigned char *)roots[root],strlen(roots[root]));
        if(fd<0){if(error!=ENOENT)++s.errors;continue;}
        DIR *dir=fdopendir(fd);
        if(!dir){error=errno;close(fd);++s.errors;
            log("SWEET PCON WALK root=%u result=%d",root,-error);continue;}
        ++s.opened;
        while(!s.result){
            errno=0;struct dirent *entry=readdir(dir);
            if(!entry){if(errno){++s.errors;log("SWEET PCON WALK root=%u result=%d",root,-errno);}break;}
            const char *name=entry->d_name;if(!strcmp(name,".") || !strcmp(name,".."))continue;
            if(s.examined==PCON_ENTRIES){s.result=-E2BIG;break;}
            unsigned id=++s.examined;char full[PCFG_PATH];
            int length=snprintf(full,sizeof(full),"%s/%s",roots[root],name);
            if(length<=0 || (size_t)length>=sizeof(full)){s.result=-ENAMETOOLONG;break;}
            struct stat catalog;int result=fstatat(dirfd(dir),name,&catalog,AT_SYMLINK_NOFOLLOW)?-errno:0;
            char kind=result?'E':S_ISDIR(catalog.st_mode)?'D':S_ISREG(catalog.st_mode)?'F':S_ISLNK(catalog.st_mode)?'L':'O';
            log("SWEET PCON ENTRY id=%u root=%u kind=%c path_bytes=%d result=%d",id,root,kind,length,result);
            pcon_ranges(log,pause,"PATH",id,(const unsigned char *)full,(size_t)length);
            bool captured=false;size_t bytes=0;
            if(!result && kind=='D'){
                int child=openat(dirfd(dir),name,O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC);
                if(child<0)result=-errno;
                else{
                    struct stat current;
                    if(fstat(child,&current) || !pcfg_same_stat(&catalog,&current))result=-ESTALE;
                    else{
                        const char *metadata=".com.apple.mobile_container_manager.metadata.plist";
                        struct stat file;
                        if(fstatat(child,metadata,&file,AT_SYMLINK_NOFOLLOW))result=errno==ENOENT?1:-errno;
                        else if(!S_ISREG(file.st_mode))result=S_ISLNK(file.st_mode)?-ELOOP:-EINVAL;
                        else if(file.st_size<=0 || file.st_size>PCFG_FILE_BYTES)result=-EFBIG;
                        else if(s.files==PCON_FILES || (uint64_t)file.st_size>PCON_TOTAL_BYTES-s.bytes){
                            s.result=-E2BIG;result=-E2BIG;
                        }else{
                            result=pcfg_read_file(&reader,child,metadata,&file,&bytes);
                            if(result==1 || (!result && !pcon_plist_signature(reader.buffer,bytes)))result=-EBADMSG;
                            captured=!result;
                        }
                    }
                    close(child);
                }
            }else if(!result)result=1;
            if(captured){
                unsigned char digest[32];char hex[65];sweet_cache_digest(reader.buffer,bytes,digest);pcfg_hex(digest,32,hex);
                log("SWEET PCON FILE id=%u bytes=%zu sha256=%s stable=1",id,bytes,hex);
                pcon_ranges(log,pause,"DATA",id,reader.buffer,bytes);
                ++s.files;s.bytes+=(unsigned)bytes;
                if(pcon_is_posterboard_metadata(reader.buffer,bytes) && poster_count<PCON_INNER_ROOTS_MAX){
                    poster_ids[poster_count]=id;memcpy(poster_paths[poster_count],full,(size_t)length+1);++poster_count;
                }
            }else if(result<0)++s.errors;else ++s.skipped;
            log("SWEET PCON ITEMEND id=%u result=%d captured=%u bytes=%zu",id,result,captured,captured?bytes:0);
        }
        closedir(dir);
    }
    if(!s.result){
        for(unsigned ir=0;ir<poster_count;++ir){
            int fd=pcfg_open_root(poster_paths[ir]);int error=fd<0?errno:0;
            log("SWEET PCON INNERROOT index=%u container_id=%u path_bytes=%zu result=%d",
                ir,poster_ids[ir],strlen(poster_paths[ir]),-error);
            pcon_ranges(log,pause,"INNERROOTPATH",ir,(const unsigned char *)poster_paths[ir],strlen(poster_paths[ir]));
            ++s.inner_roots;
            if(fd<0){++s.inner_errors;continue;}
            pcon_walk_inner(&s,&reader,fd,poster_paths[ir],ir,0);
        }
    }
    log("SWEET PCON END result=%d roots=%u opened=%u examined=%u files=%u bytes=%u skipped=%u errors=%u inner_roots=%u inner_entries=%u inner_files=%u inner_bytes=%u inner_skipped=%u inner_errors=%u inner_truncated=%u read_only=1",
        s.result,s.roots,s.opened,s.examined,s.files,s.bytes,s.skipped,s.errors,
        s.inner_roots,s.inner_entries,s.inner_files,s.inner_bytes,s.inner_skipped,s.inner_errors,s.inner_truncated);
    free(reader.buffer);errno=incoming;return s;
}
static inline struct SweetPosterContainerSummary sweet_poster_container_snapshot(
    SweetPosterConfigLog log,SweetPosterConfigPause pause)
{
    static const char *const roots[]={"/private/var/mobile/Containers/Data/Application",
        "/private/var/mobile/Containers/Shared/AppGroup","/private/var/containers/Data/System",
        "/private/var/containers/Shared/SystemGroup"};
    return sweet_poster_container_snapshot_at(roots,PCON_ROOTS,log,pause);
}
