/* SPDX-License-Identifier: BSD-2-Clause
 * Read only MCM metadata across 5 roots (incl. PluginKitPlugin), active config metadata, and bounded .atx stats. */
#pragma once
#include "PosterConfigSnapshot.h"

enum {
    PCON_ROOTS=5, PCON_ENTRIES=1024, PCON_FILES=1024, PCON_TOTAL_BYTES=1048576,
    PCON_INNER_ROOTS_MAX=16, PCON_INNER_DEPTH=10, PCON_INNER_ENTRIES=1024,
    PCON_INNER_FILES=64, PCON_INNER_TOTAL_BYTES=262144,
    PCON_ATX_MAX_FILES=8, PCON_ATX_MAX_BYTES=4194304, PCON_ATX_HEAD_BYTES=64
};
enum { PCON_TARGET_NONE=0, PCON_TARGET_PAPERBOARD=1, PCON_TARGET_SPRINGBOARD=2, PCON_TARGET_PLUGINKIT=3 };
struct SweetPosterContainerSummary {
    unsigned roots,opened,examined,files,bytes,skipped,errors;int result;
    unsigned inner_roots,inner_entries,inner_files,inner_bytes,inner_skipped,inner_errors,inner_truncated;
    unsigned atx_files;
    uint64_t atx_bytes;
};
static inline bool pcon_plist_signature(const unsigned char *p,size_t n)
{
    if(n>=8 && !memcmp(p,"bplist00",8))return true;
    size_t at=0;while(at<n && (p[at]==' ' || p[at]=='\n' || p[at]=='\r' || p[at]=='\t'))++at;
    return (n-at>=5 && !memcmp(p+at,"<?xml",5)) || (n-at>=6 && !memcmp(p+at,"<plist",6));
}
static inline unsigned char pcon_lower(unsigned char c){return c>='A' && c<='Z'?(unsigned char)(c-'A'+'a'):c;}
static inline bool pcon_contains_ci(const unsigned char *hay,size_t hay_len,const char *needle)
{
    size_t needle_len=strlen(needle);
    if(!needle_len || hay_len<needle_len)return false;
    for(size_t i=0;i+needle_len<=hay_len;++i){
        size_t j=0;
        while(j<needle_len && pcon_lower(hay[i+j])==pcon_lower((unsigned char)needle[j]))++j;
        if(j==needle_len)return true;
    }
    return false;
}
static inline uint64_t pcon_be_u(const unsigned char *p,size_t sz)
{
    uint64_t v=0;for(size_t i=0;i<sz;++i)v=(v<<8)|p[i];return v;
}
static inline bool pcon_bplist_int(const unsigned char *p,size_t limit,size_t pos,uint64_t *val,size_t *next_pos)
{
    if(pos>=limit)return false;
    unsigned char m=p[pos];if((m&0xF0)!=0x10)return false;
    unsigned exp=m&0x0F;if(exp>3)return false;
    size_t sz=(size_t)1u<<exp;if(limit-pos-1<sz)return false;
    *val=pcon_be_u(p+pos+1,sz);*next_pos=pos+1+sz;return true;
}
static inline bool pcon_bplist_ascii(const unsigned char *p,size_t off_tbl,size_t off_sz,
    uint64_t num_obj,uint64_t idx,const unsigned char **s,size_t *slen)
{
    if(idx>=num_obj)return false;
    uint64_t off=pcon_be_u(p+off_tbl+(size_t)idx*off_sz,off_sz);
    if(off>=off_tbl)return false;
    unsigned char m=p[off];if((m&0xF0)!=0x50)return false;
    uint64_t len=m&0x0F;size_t pos=(size_t)off+1;
    if(len==0x0F && !pcon_bplist_int(p,off_tbl,pos,&len,&pos))return false;
    if(len>(uint64_t)(off_tbl-pos))return false;
    *s=p+pos;*slen=(size_t)len;return true;
}
static inline bool pcon_extract_identifier(const unsigned char *p,size_t n,const unsigned char **out,size_t *out_len)
{
    static const char key[]="MCMMetadataIdentifier";
    const size_t key_len=sizeof(key)-1;
    if(n>=40 && !memcmp(p,"bplist00",8)){
        size_t off_sz=p[n-26],ref_sz=p[n-25];
        if(!(off_sz==1||off_sz==2||off_sz==4||off_sz==8))return false;
        if(!(ref_sz==1||ref_sz==2||ref_sz==4||ref_sz==8))return false;
        uint64_t num_obj=pcon_be_u(p+n-24,8),top_obj=pcon_be_u(p+n-16,8),off_tbl=pcon_be_u(p+n-8,8);
        if(!num_obj || top_obj>=num_obj || off_tbl>=n-32)return false;
        if(num_obj>(uint64_t)((n-32)-off_tbl)/off_sz)return false;
        uint64_t top_off=pcon_be_u(p+off_tbl+(size_t)top_obj*off_sz,off_sz);
        if(top_off>=off_tbl)return false;
        unsigned char m=p[top_off];if((m&0xF0)!=0xD0)return false;
        uint64_t count=m&0x0F;size_t pos=(size_t)top_off+1;
        if(count==0x0F && !pcon_bplist_int(p,(size_t)off_tbl,pos,&count,&pos))return false;
        if(count>(uint64_t)((size_t)off_tbl-pos)/(2*ref_sz))return false;
        for(uint64_t i=0;i<count;++i){
            uint64_t k_idx=pcon_be_u(p+pos+(size_t)i*ref_sz,ref_sz);
            uint64_t v_idx=pcon_be_u(p+pos+(size_t)(count+i)*ref_sz,ref_sz);
            const unsigned char *ks=NULL;size_t klen=0;
            if(pcon_bplist_ascii(p,(size_t)off_tbl,off_sz,num_obj,k_idx,&ks,&klen) &&
               klen==key_len && !memcmp(ks,key,key_len))
                return pcon_bplist_ascii(p,(size_t)off_tbl,off_sz,num_obj,v_idx,out,out_len);
        }
        return false;
    }
    static const char xml_key[]="<key>MCMMetadataIdentifier</key>";
    const size_t xk_len=sizeof(xml_key)-1;
    for(size_t i=0;i+xk_len<n;++i){
        if(p[i]=='<' && !memcmp(p+i,xml_key,xk_len)){
            size_t pos=i+xk_len;
            while(pos<n && (p[pos]==' '||p[pos]=='\n'||p[pos]=='\r'||p[pos]=='\t'))++pos;
            if(n-pos<8 || memcmp(p+pos,"<string>",8))return false;
            pos+=8;
            for(size_t end=pos;end+9<=n;++end){
                if(p[end]=='<' && !memcmp(p+end,"</string>",9)){*out=p+pos;*out_len=end-pos;return true;}
            }
            return false;
        }
    }
    return false;
}
static inline bool pcon_plugin_keyword(const unsigned char *s,size_t len)
{
    return pcon_contains_ci(s,len,"poster") || pcon_contains_ci(s,len,"wallpaper") ||
        pcon_contains_ci(s,len,"aegir") || pcon_contains_ci(s,len,"paperboard") ||
        pcon_contains_ci(s,len,"lockscreen");
}
static inline int pcon_classify_inner_target(unsigned root,const unsigned char *p,size_t n)
{
    const unsigned char *ident=NULL;size_t ilen=0;
    if(!pcon_extract_identifier(p,n,&ident,&ilen) || !ilen)return PCON_TARGET_NONE;
    if(ilen==20 && !memcmp(ident,"com.apple.PaperBoard",20))return PCON_TARGET_PAPERBOARD;
    if(ilen==21 && !memcmp(ident,"com.apple.springboard",21))return PCON_TARGET_SPRINGBOARD;
    if(root==4 && pcon_plugin_keyword(ident,ilen))return PCON_TARGET_PLUGINKIT;
    return PCON_TARGET_NONE;
}
static inline bool pcon_springboard_relevant(const char *path)
{
    size_t len=strlen(path);
    return pcon_plugin_keyword((const unsigned char *)path,len) ||
        pcon_contains_ci((const unsigned char *)path,len,"lockbackground") ||
        pcon_contains_ci((const unsigned char *)path,len,"homebackground") ||
        pcon_contains_ci((const unsigned char *)path,len,"springboard");
}
static inline bool pcon_skip_inner_dir(const char *name)
{
    return !strcmp(name,"Caches") || !strcmp(name,"tmp") ||
        !strcmp(name,"descriptors") || !strcmp(name,"staticdescriptors") ||
        !strcmp(name,"GalleryCache");
}
static inline bool pcon_is_atx_name(const char *name)
{
    const char *suffix=strrchr(name,'.');
    return suffix && !strcasecmp(suffix,".atx");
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
struct SweetPosterAtxStat {
    size_t bytes,head_bytes;
    unsigned char digest[32];
    unsigned char head[PCON_ATX_HEAD_BYTES];
    uint64_t zero_bytes,nonzero_bytes,payload_bytes,payload_nonzero;
    unsigned payload_min,payload_max;
};
static inline int pcon_stat_atx(struct SweetPosterConfigCapture *c,int parent,const char *name,
    const struct stat *catalog,struct SweetPosterAtxStat *out)
{
    memset(out,0,sizeof(*out));
    int fd=openat(parent,name,O_RDONLY|O_NONBLOCK|O_NOFOLLOW|O_CLOEXEC);if(fd<0)return -errno;
    struct stat before,after;int result=0;
    if(fstat(fd,&before) || !S_ISREG(before.st_mode) || !pcfg_same_stat(catalog,&before))result=-ESTALE;
    size_t size=result?0:(size_t)before.st_size,total=0;
    if(!result && (!size || size>PCON_ATX_MAX_BYTES))result=-EFBIG;
    SweetCacheHash h;if(!result)sweet_cache_hash_init(&h);
    unsigned pmin=255,pmax=0;
    while(!result && total<size){
        size_t want=size-total;if(want>PCFG_FILE_BYTES)want=PCFG_FILE_BYTES;
        ssize_t n=read(fd,c->buffer,want);
        if(n<0 && errno==EINTR)continue;
        if(n<=0){result=n<0?-errno:-EIO;break;}
        sweet_cache_hash_add(&h,c->buffer,(size_t)n);
        for(size_t i=0;i<(size_t)n;++i){
            unsigned char b=c->buffer[i];
            size_t pos=total+i;
            if(pos<PCON_ATX_HEAD_BYTES)out->head[out->head_bytes++]=b;
            else{
                ++out->payload_bytes;
                if(b)++out->payload_nonzero;
                if(b<pmin)pmin=b;
                if(b>pmax)pmax=b;
            }
            if(b)++out->nonzero_bytes;else ++out->zero_bytes;
        }
        total+=(size_t)n;
    }
    if(!result && (fstat(fd,&after) || !pcfg_same_stat(&before,&after)))result=-ESTALE;
    close(fd);
    if(!result){
        sweet_cache_hash_end(&h,out->digest);out->bytes=size;
        out->payload_min=out->payload_bytes?pmin:0;out->payload_max=out->payload_bytes?pmax:0;
    }
    return result;
}
static inline void pcon_walk_inner(struct SweetPosterContainerSummary *s,
    struct SweetPosterConfigCapture *reader,int fd,const char *path,size_t root_len,unsigned root,unsigned depth,bool filter_files)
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
                    else pcon_walk_inner(s,reader,child,full,root_len,root,depth+1,filter_files);
                }
            }else{
                ++s->inner_skipped;
                if(depth>=PCON_INNER_DEPTH)s->inner_truncated=1;
            }
        }else if(kind=='F' && pcon_is_atx_name(name) && (!filter_files || pcon_springboard_relevant(full+root_len)) && st.st_size>0 && st.st_size<=PCON_ATX_MAX_BYTES){
            if(s->atx_files<PCON_ATX_MAX_FILES){
                struct SweetPosterAtxStat st_atx;
                result=pcon_stat_atx(reader,dirfd(dir),name,&st,&st_atx);
                if(!result){
                    char sha_hex[65],head_hex[PCON_ATX_HEAD_BYTES*2+1];
                    pcfg_hex(st_atx.digest,32,sha_hex);
                    pcfg_hex(st_atx.head,st_atx.head_bytes,head_hex);
                    reader->log("SWEET PCON ATXSTAT id=%u bytes=%zu sha256=%s zero=%llu nonzero=%llu payload_bytes=%llu payload_nonzero=%llu payload_min=%u payload_max=%u head_bytes=%zu head=%s stable=1",
                        id,st_atx.bytes,sha_hex,(unsigned long long)st_atx.zero_bytes,(unsigned long long)st_atx.nonzero_bytes,
                        (unsigned long long)st_atx.payload_bytes,(unsigned long long)st_atx.payload_nonzero,
                        st_atx.payload_min,st_atx.payload_max,st_atx.head_bytes,head_hex);
                    if(reader->pause)reader->pause();
                    ++s->atx_files;s->atx_bytes+=(uint64_t)st_atx.bytes;
                }else ++s->inner_errors;
                reader->log("SWEET PCON INNEREND id=%u result=%d captured=0 bytes=0",id,result);
            }else{
                s->inner_truncated=1;++s->inner_skipped;
                reader->log("SWEET PCON INNEREND id=%u result=0 captured=0 bytes=0",id);
            }
        }else if(kind=='F' && !pcon_skip_inner_file(name) && (!filter_files || pcon_springboard_relevant(full+root_len)) && st.st_size>0 && st.st_size<=PCFG_FILE_BYTES){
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
static inline struct SweetPosterContainerSummary sweet_poster_container_snapshot_at_r5(
    const char *const *roots,size_t count,const char *datastore_path,
    SweetPosterConfigLog log,SweetPosterConfigPause pause)
{
    int incoming=errno;struct SweetPosterContainerSummary s={0};
    struct SweetPosterConfigCapture reader={0};reader.log=log;reader.pause=pause;
    char inner_paths[PCON_INNER_ROOTS_MAX][PCFG_PATH];
    unsigned inner_ids[PCON_INNER_ROOTS_MAX];
    int inner_kinds[PCON_INNER_ROOTS_MAX];
    unsigned inner_count=0;
    char plugin_paths[PCON_INNER_ROOTS_MAX][PCFG_PATH];
    unsigned plugin_ids[PCON_INNER_ROOTS_MAX];
    unsigned plugin_count=0;
    char pb_paths[2][PCFG_PATH];unsigned pb_ids[2];unsigned pb_count=0;
    char sb_paths[2][PCFG_PATH];unsigned sb_ids[2];unsigned sb_count=0;
    if(!roots || !log || count!=PCON_ROOTS){s.result=-EINVAL;errno=incoming;return s;}
    for(size_t i=0;i<count;++i)if(!roots[i] || roots[i][0]!='/' || strlen(roots[i])>=PCFG_PATH){
        s.result=-EINVAL;errno=incoming;return s;}
    if(datastore_path && (datastore_path[0]!='/' || strlen(datastore_path)>=PCFG_PATH)){
        s.result=-EINVAL;errno=incoming;return s;}
    s.roots=(unsigned)count;reader.buffer=malloc(PCFG_FILE_BYTES);
    if(!reader.buffer)s.result=-ENOMEM;
    log("SWEET PCON BEGIN revision=5 roots=5 max_entries=1024 max_files=1024 max_bytes=1048576 inner_max_roots=16 inner_max_entries=1024 inner_max_files=64 inner_max_bytes=262144 inner_max_depth=10 atx_max_files=8 atx_max_bytes=4194304 atx_head_bytes=64 read_only=1");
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
                int target=pcon_classify_inner_target(root,reader.buffer,bytes);
                if(target==PCON_TARGET_PAPERBOARD && pb_count<2){
                    pb_ids[pb_count]=id;memcpy(pb_paths[pb_count],full,(size_t)length+1);++pb_count;
                }else if(target==PCON_TARGET_SPRINGBOARD && sb_count<2){
                    sb_ids[sb_count]=id;memcpy(sb_paths[sb_count],full,(size_t)length+1);++sb_count;
                }else if(target==PCON_TARGET_PLUGINKIT){
                    if(plugin_count<PCON_INNER_ROOTS_MAX){
                        plugin_ids[plugin_count]=id;memcpy(plugin_paths[plugin_count],full,(size_t)length+1);++plugin_count;
                    }else s.inner_truncated=1;
                }
            }else if(result<0)++s.errors;else ++s.skipped;
            log("SWEET PCON ITEMEND id=%u result=%d captured=%u bytes=%zu",id,result,captured,captured?bytes:0);
        }
        closedir(dir);
    }
    if(!s.result){
        if(datastore_path && inner_count<PCON_INNER_ROOTS_MAX){
            inner_ids[inner_count]=0;inner_kinds[inner_count]=PCON_TARGET_NONE;
            memcpy(inner_paths[inner_count],datastore_path,strlen(datastore_path)+1);++inner_count;
        }
        for(unsigned i=0;i<pb_count && inner_count<PCON_INNER_ROOTS_MAX;++i){
            inner_ids[inner_count]=pb_ids[i];inner_kinds[inner_count]=PCON_TARGET_PAPERBOARD;
            memcpy(inner_paths[inner_count],pb_paths[i],strlen(pb_paths[i])+1);++inner_count;
        }
        for(unsigned i=0;i<sb_count && inner_count<PCON_INNER_ROOTS_MAX;++i){
            inner_ids[inner_count]=sb_ids[i];inner_kinds[inner_count]=PCON_TARGET_SPRINGBOARD;
            memcpy(inner_paths[inner_count],sb_paths[i],strlen(sb_paths[i])+1);++inner_count;
        }
        for(unsigned i=0;i<plugin_count;++i){
            if(inner_count<PCON_INNER_ROOTS_MAX){
                inner_ids[inner_count]=plugin_ids[i];inner_kinds[inner_count]=PCON_TARGET_PLUGINKIT;
                memcpy(inner_paths[inner_count],plugin_paths[i],strlen(plugin_paths[i])+1);++inner_count;
            }else s.inner_truncated=1;
        }
        for(unsigned ir=0;ir<inner_count;++ir){
            int fd=pcfg_open_root(inner_paths[ir]);int error=fd<0?errno:0;
            log("SWEET PCON INNERROOT index=%u container_id=%u path_bytes=%zu result=%d",
                ir,inner_ids[ir],strlen(inner_paths[ir]),-error);
            pcon_ranges(log,pause,"INNERROOTPATH",ir,(const unsigned char *)inner_paths[ir],strlen(inner_paths[ir]));
            ++s.inner_roots;
            if(fd<0){if(!(inner_ids[ir]==0 && error==ENOENT))++s.inner_errors;continue;}
            pcon_walk_inner(&s,&reader,fd,inner_paths[ir],strlen(inner_paths[ir]),ir,0,inner_kinds[ir]==PCON_TARGET_SPRINGBOARD);
        }
    }
    log("SWEET PCON END result=%d roots=%u opened=%u examined=%u files=%u bytes=%u skipped=%u errors=%u inner_roots=%u inner_entries=%u inner_files=%u inner_bytes=%u inner_skipped=%u inner_errors=%u inner_truncated=%u atx_files=%u atx_bytes=%llu read_only=1",
        s.result,s.roots,s.opened,s.examined,s.files,s.bytes,s.skipped,s.errors,
        s.inner_roots,s.inner_entries,s.inner_files,s.inner_bytes,s.inner_skipped,s.inner_errors,s.inner_truncated,
        s.atx_files,(unsigned long long)s.atx_bytes);
    free(reader.buffer);errno=incoming;return s;
}
static inline struct SweetPosterContainerSummary sweet_poster_container_snapshot_at_r4(
    const char *const *roots,size_t count,const char *datastore_path,
    SweetPosterConfigLog log,SweetPosterConfigPause pause)
{
    return sweet_poster_container_snapshot_at_r5(roots,count,datastore_path,log,pause);
}
static inline struct SweetPosterContainerSummary sweet_poster_container_snapshot_at(
    const char *const *roots,size_t count,SweetPosterConfigLog log,SweetPosterConfigPause pause)
{
    return sweet_poster_container_snapshot_at_r5(roots,count,NULL,log,pause);
}
static inline struct SweetPosterContainerSummary sweet_poster_container_snapshot(
    SweetPosterConfigLog log,SweetPosterConfigPause pause)
{
    static const char *const roots[]={"/private/var/mobile/Containers/Data/Application",
        "/private/var/mobile/Containers/Shared/AppGroup","/private/var/containers/Data/System",
        "/private/var/containers/Shared/SystemGroup",
        "/private/var/mobile/Containers/Data/PluginKitPlugin"};
    return sweet_poster_container_snapshot_at_r5(roots,PCON_ROOTS,
        "/private/var/mobile/Library/Application Support/PRBPosterExtensionDataStore",log,pause);
}
