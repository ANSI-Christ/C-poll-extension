/* * * * * * * * * * * * * * * * * */
/* MIT License                     */
/* Copyright (c) 2024 ANSI-Christ  */
/* * * * * * * * * * * * * * * * * */

#include "poll_ext.h"
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <time.h>

#ifdef offsetof
#define _POLL_OFFSETOF offsetof
#else
#define _POLL_OFFSETOF(_1_,_2_) ((size_t)&((_1_*)0)->_2_)
#endif

#ifdef _WIN32

#define NOMINMAX
#ifdef POLL_BY_SELECT
#include <winsock.h>
#define _POLL_WSA 0x0101
#else
#include <winsock2.h>
#define _POLL_WSA 0x0202
#endif
#undef NOMINMAX

static WORD _poll_WSA=_POLL_WSA;

static void _poll_cleanup(void){
    if(_poll_WSA!=-1) WSACleanup();
}

static int _poll_startup(void){
    if(_poll_WSA!=-1){
        WSADATA w; const int e=WSAStartup(_poll_WSA,&w);
        if(e) return e;
        if(w.wVersion!=_poll_WSA){
            _poll_cleanup();
            return WSAVERNOTSUPPORTED;
        }
    } return 0;
}

static int _poll_getopt(SOCKET s,const int o,void * const p,int l){
    return getsockopt(s,SOL_SOCKET,o,(char*)p,&l);
}

static int _poll_pipe(void * const s){
    SOCKET r,w;
    struct sockaddr_in a[2];
    int l[2]={sizeof(*a),sizeof(*a)};
    unsigned char * const ip=(unsigned char*)&a->sin_addr;
    if( (r=socket(AF_INET,SOCK_DGRAM,0))==INVALID_SOCKET ) goto _clean1;
    if( (w=socket(AF_INET,SOCK_DGRAM,0))==INVALID_SOCKET ) goto _clean2;
    memset(a,0,sizeof(*a)); a->sin_family=AF_INET; a->sin_port=0; ip[0]=127; ip[3]=1; a[1]=*a;
    if(bind(r,(struct sockaddr*)(a+0),*l)==SOCKET_ERROR || bind(w,(struct sockaddr*)(a+1),*l)==SOCKET_ERROR) goto _clean3;
    if(getsockname(r,(struct sockaddr*)(a+0),l+0)==SOCKET_ERROR || getsockname(w,(struct sockaddr*)(a+1),l+1)==SOCKET_ERROR) goto _clean3;
    if(connect(r,(struct sockaddr*)(a+1),l[1])==SOCKET_ERROR || connect(w,(struct sockaddr*)(a+0),l[0])==SOCKET_ERROR) goto _clean3;
    ((SOCKET*)s)[0]=r; ((SOCKET*)s)[1]=w;
    return 1;
_clean3:
    closesocket(w);
_clean2:
    closesocket(r);
_clean1:
    return 0;
}

int socket_mode(void * const s,const int b){
    u_long opt=!b; return ioctlsocket(*(SOCKET*)s,FIONBIO,&opt);
}

#define _poll_hash(_1_) ((sizeof(SOCKET) == 2 ? _SOCK_HASH16 : (sizeof(SOCKET) == 4 ? _SOCK_HASH32 : _SOCK_HASH64) ) * (size_t)(_1_))
#define _SOCK_HASH16 ((size_t)0x9E37u)
#define _SOCK_HASH32 (_SOCK_HASH16*256*(size_t)256 + 0x79B9u)
#define _SOCK_HASH64 (_SOCK_HASH32*256*(size_t)256 + (size_t)0x7F4Au*256*(size_t)256 + 0x7C15u)

#else

#include <sys/types.h>
#include <sys/socket.h>
#ifdef POLL_BY_SELECT
#include <sys/time.h>
#include <sys/select.h>
#define _POLL_BY_SELECT_UNIX
#else
#include <poll.h>
#endif
#include <fcntl.h>
#include <unistd.h>

typedef int SOCKET;
#define INVALID_SOCKET -1
#define SOCKET_ERROR   -1
#define closesocket close
#define WSASetLastError(_1_) errno=(_1_)
#define WSAGetLastError() errno
#define WSAPoll poll
#define WSAELOOP ELOOP
#define WSAEINTR EINTR
#define WSAEBADF EBADF
#define WSAEINVAL EINVAL
#define WSAENOBUFS ENOBUFS
#define WSAETIMEDOUT ETIMEDOUT
#define WSAEAFNOSUPPORT EAFNOSUPPORT
#define SD_SEND SHUT_WR
#define SD_BOTH SHUT_RDWR
#define SD_RECEIVE SHUT_RD
#define _poll_startup() 0
#define _poll_cleanup() while(0)
#define _poll_hash(_1_) (_1_)

static int _poll_getopt(SOCKET s,const int o,void * const p,int l){
    const union{
        int(*_)(SOCKET); struct msghdr *h;
        int(*f)(SOCKET,int,int,void*,void*);
    }u={(int(*)(SOCKET))getsockopt};
    if(sizeof(u.h->msg_namelen)==sizeof(long)){long x=l; return u.f(s,SOL_SOCKET,o,p,&x);} else
    if(sizeof(u.h->msg_namelen)==sizeof(size_t)){size_t x=l; return u.f(s,SOL_SOCKET,o,p,&x);} else
    return u.f(s,SOL_SOCKET,o,p,&l);
}

static int _poll_pipe(void * const s){
    return socketpair(AF_UNIX,SOCK_DGRAM,0,(SOCKET*)s)!=SOCKET_ERROR;
}

int socket_mode(void * const _s,const int b){
    SOCKET s=*(SOCKET*)_s;
    int m=fcntl(s,F_GETFL);
    if(m==SOCKET_ERROR) return SOCKET_ERROR;
    if(b) m&=~O_NONBLOCK;
    else m|=O_NONBLOCK;
    return fcntl(s,F_SETFL,m);
}

#endif

#define _poll_setopt(_s_,_o_,_p_,_l_) setsockopt((_s_),SOL_SOCKET,(_o_),(const char*)(_p_),(_l_))

#define _WSAEUNKNOWN -1

#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

#ifndef POLLIN
static void WARNING___POLL_BY_SELECT(int WARNING___POLL_BY_SELECT_){char _WARNING___POLL_BY_SELECT[1]={0,0};}
#define POLLIN 1
#define POLLOUT 2
#define POLLERR 4
#define POLLNVAL 8
struct pollfd{
    SOCKET fd;
    short events, revents;
};
static int WSAPoll(struct pollfd * const p,const int cnt,const int timeout){
    struct timeval t={timeout/1000,1000*(timeout%1000)};
    SOCKET max=p->fd; int i,s,c;
    fd_set set[3]; FD_ZERO(set);FD_ZERO(set+1);FD_ZERO(set+2);
    for(i=0;i<cnt;++i){
        if(p[i].events & POLLIN) FD_SET(p[i].fd,set);
        if(p[i].events & POLLOUT) FD_SET(p[i].fd,set+1);
        FD_SET(p[i].fd,set+2);
        #ifdef _POLL_BY_SELECT_UNIX
        if(p[i].fd>max) max=p[i].fd;
        #endif
    }
    if((s=select(max+1,set,set+1,set+2,timeout<0?NULL:&t))!=SOCKET_ERROR)
        for(c=s,i=s=0;c && i<cnt;++i){
            int e=0;
            if(FD_ISSET(p[i].fd,set+0)){--c; e=1; p[i].revents|=POLLIN;}
            if(FD_ISSET(p[i].fd,set+1)){--c; e=1; p[i].revents|=POLLOUT;}
            if(FD_ISSET(p[i].fd,set+2)){--c; e=1; p[i].revents|=POLLERR;}
            s+=e;
        }
    return s;
}
static unsigned int _poll_szlim(const unsigned int size){
    return size>FD_SETSIZE ? FD_SETSIZE : size;
}
#else
#define _poll_szlim(_1_) (_1_)
#endif

#define _poll_time() time(NULL)
#define _poll_tid() (&errno)

struct pollcb{
    void(*f)(int,void*);
    void *a;
    time_t t;
};

struct pollcmd{
    struct pollcb cb;
    SOCKET fd;
    short ev;
    char size;
};

struct polllp{
    void*(*allocator)(size_t);
    void(*deallocator)(void*);
    size_t(*inc)(size_t);
    struct pollcb *cb;
    struct pollfd *fd;
    unsigned int count, size, timers;
    time_t abstime;
    struct pollcb _cb[192];
    struct pollfd _fd[192];
};

static struct pollsp{
    SOCKET r,w;
    int *tid;
    struct polllp *lp;
}_gpoll_sp[1];

static struct{
    struct pollsp *sp;
    unsigned int size, count;
}_gpoll={_gpoll_sp,sizeof(_gpoll_sp)/sizeof(*_gpoll_sp),0};


static int _poll_getcmd(SOCKET s,struct pollcmd * const cmd){
    int c; while( (c=recv(s,(char*)cmd,_POLL_OFFSETOF(struct pollcmd,size)+1,MSG_NOSIGNAL))==SOCKET_ERROR && WSAGetLastError()==WSAEINTR );
    return c==_POLL_OFFSETOF(struct pollcmd,size);
}

static int _poll_setcmd(SOCKET s,const struct pollcmd * const cmd){
    while(send(s,(const char*)cmd,_POLL_OFFSETOF(struct pollcmd,size),MSG_NOSIGNAL)!=_POLL_OFFSETOF(struct pollcmd,size))
        if(WSAGetLastError()!=WSAEINTR) return WSAELOOP;
    return 0;
}

static size_t _poll_inc(const size_t s){
    return s<<1;
}

static int _poll_resize(struct polllp * const lp){
    if(lp->count<lp->size){return 1;}{
    const unsigned int size=_poll_szlim(lp->inc(lp->size));
    if(size>lp->size){
        struct pollfd * const fd=(struct pollfd*)lp->allocator(sizeof(*fd)*size);
        struct pollcb * const cb=(struct pollcb*)lp->allocator(sizeof(*cb)*size);
        if(fd && cb){
            memcpy(fd,lp->fd,sizeof(*fd)*lp->count); if(lp->fd!=lp->_fd){lp->deallocator(lp->fd);} lp->fd=fd;
            memcpy(cb,lp->cb,sizeof(*cb)*lp->count); if(lp->cb!=lp->_cb){lp->deallocator(lp->cb);} lp->cb=cb;
            lp->size=size; return 1;
        }else if(fd) lp->deallocator(fd); else lp->deallocator(cb);
    }
    return 0;
}}

static int _poll_init(struct polllp * const lp,struct pollsp * const sp,const struct poll_loop * const cfg){
    lp->allocator=(cfg->allocator ? cfg->allocator : malloc);
    lp->deallocator=(cfg->deallocator ? cfg->deallocator : free);
    lp->inc=(cfg->resizer ? cfg->resizer : _poll_inc);
    lp->cb=lp->_cb; lp->fd=lp->_fd;
    lp->count=_poll_szlim(cfg->reserv);
    lp->size=_poll_szlim(sizeof(lp->_fd)/sizeof(*lp->_fd));
    if(!_poll_resize(lp)) return WSAENOBUFS;
    lp->fd->fd=sp->r; lp->fd->events=POLLIN; lp->fd->revents=0;
    lp->count=1; lp->timers=0; lp->abstime=_poll_time()+86400;
    sp->tid=_poll_tid(); sp->lp=lp; return 0;
}

static void _poll_close(struct polllp * const lp,struct pollsp * const sp){
    struct pollcmd cmd;
    shutdown(sp->w,SD_SEND);
    for(lp->size=0;--lp->count;)
        lp->cb[lp->count].f(WSAELOOP,lp->cb[lp->count].a);
    if(lp->cb!=lp->_cb) lp->deallocator(lp->cb);
    if(lp->fd!=lp->_fd) lp->deallocator(lp->fd);
    while(_poll_getcmd(sp->r,&cmd))
        if(cmd.ev) cmd.cb.f(WSAELOOP,cmd.cb.a);
    _poll_setcmd(sp->r,&cmd);
}

static int _poll_add(struct polllp * const lp,const struct pollcmd * const cmd){
    if(_poll_resize(lp)){
        const unsigned int i=lp->count++;
        lp->cb[i]=cmd->cb;
        lp->fd[i].fd=cmd->fd;
        lp->fd[i].events=cmd->ev;
        lp->fd[i].revents=0;
        if(cmd->cb.t){
            if(cmd->cb.t<lp->abstime)
                lp->abstime=cmd->cb.t;
            ++lp->timers;
        }
        return 0;
    }
    return WSAENOBUFS;
}

static void _poll_del(struct polllp * const lp,const unsigned int i,const int err){
    void(* const f)(int,void*)=lp->cb[i].f;
    void * const a=lp->cb[i].a;
    const unsigned int x=--lp->count;
    if(i!=x){
        lp->cb[i]=lp->cb[x];
        lp->fd[i]=lp->fd[x];
    }
    f(err,a);
}

static int _poll_req(void * const _s,const int e,void(* const f)(int,void*),void * const a,const time_t t){
    SOCKET s; if(!_gpoll.count) return WSAELOOP;
    if(!_s || (s=*(SOCKET*)_s)==INVALID_SOCKET || !f) return WSAEINVAL;
    #ifdef _POLL_BY_SELECT_UNIX
    if(s>=FD_SETSIZE) return WSAENOBUFS;
    #endif
    {
        const struct pollcmd cmd[1]={{{f,a,t},s,(short)e,0}};
        const struct pollsp * const sp=_gpoll.sp+(_poll_hash(s)%_gpoll.count);
        if(sp->tid==_poll_tid()){
            if(sp->lp->size) return _poll_add(sp->lp,cmd);
            return WSAELOOP;
        } return _poll_setcmd(sp->w,cmd);
    }
}

void poll_unloop(const int wait){
    struct pollsp * const sp=_gpoll.sp;
    struct pollcmd cmd; unsigned int i;
    for(i=_gpoll.count,cmd.ev=0;i--;)
        _poll_setcmd(sp[i].w,&cmd);
    if(!wait) return;
    for(i=_gpoll.count;i--;){
        _poll_getcmd(sp[i].w,&cmd);
        shutdown(sp[i].w,SD_RECEIVE);
    }
}

void poll_cleanup(void){
    unsigned int i=_gpoll.count;
    if(i){
        struct pollsp * const sp=_gpoll.sp;
        poll_unloop(1);
        while(i--){
            closesocket(sp[i].r);
            closesocket(sp[i].w);
        }
        _poll_cleanup();
        _gpoll.count=0;
    }
}

int poll_config(void *p[][4],const unsigned int c,const int WSA){
    if(c>1){
        #ifdef _POLL_BY_SELECT_UNIX
        return WSAELOOP;
        #endif
        if(!p) return WSAEINVAL;
        _gpoll.sp=(struct pollsp*)p; _gpoll.size=c;
    }else{
        _gpoll.sp=_gpoll_sp; _gpoll.size=sizeof(_gpoll_sp)/sizeof(*_gpoll_sp);
    }
    #ifdef _WIN32
    _poll_WSA=(WSA ? WSA : _POLL_WSA);
    #endif
    return 0; _gpoll.size=(unsigned int)WSA;
}

void poll_loop(const struct poll_loop cfg[1]){
    struct polllp lp[1];
    struct pollsp * const sp=_gpoll.sp+_gpoll.count;
    unsigned int t=_gpoll.count;
    long timeout;

    if(t==_gpoll.size) return cfg->init(WSAELOOP,cfg->iarg);

    if(!t){
        const int e=_poll_startup();
        if(e) return cfg->init(e,cfg->iarg);
    }

    if(_poll_pipe(sp)){
        #ifdef SO_NOSIGPIPE
        const int opt=1;
        _poll_setopt(sp->r,SO_NOSIGPIPE,&opt,sizeof(opt));
        _poll_setopt(sp->w,SO_NOSIGPIPE,&opt,sizeof(opt));
        #endif
        socket_mode(&sp->r,0);
    }else{
        const int e=WSAGetLastError();
        if(!t) _poll_cleanup();
        return cfg->init(e?e:_WSAEUNKNOWN,cfg->iarg);
    }

    if(_poll_init(lp,sp,cfg)){
        closesocket(sp->r); closesocket(sp->w);
        if(!t) _poll_cleanup();
        return cfg->init(WSAENOBUFS,cfg->iarg);
    }

    ++_gpoll.count;
    cfg->init(0,cfg->iarg);

    if( (t=lp->timers) ){
        lp->timers=0;
        timeout=lp->abstime-_poll_time();
        timeout*=(timeout>0)*1000;
    }else timeout=-1;

    while('0'){
        unsigned int c=WSAPoll(lp->fd,lp->count,timeout);
        if((int)c!=SOCKET_ERROR){
            const time_t now=_poll_time();
            unsigned int i=lp->count;
            lp->abstime=now+86400;

            if(c && lp->fd->revents){
                struct pollcmd cmd; unsigned int repeat=20;
                --c; lp->fd->revents=0;
                while(_poll_getcmd(sp->r,&cmd) && --repeat){
                    if(!cmd.ev) goto _exit_mark;
                    if(_poll_add(lp,&cmd))
                        cmd.cb.f(WSAENOBUFS,cmd.cb.a);
                }
            }

            while((c|t) && --i){
                const time_t tm=lp->cb[i].t;
                const short ev=lp->fd[i].revents;
                if(ev){
                    int err=0;
                    if(ev & POLLNVAL) err=WSAEBADF;
                    else if(ev & POLLERR){
                        if(_poll_getopt(lp->fd[i].fd,SO_ERROR,&err,sizeof(err))==SOCKET_ERROR)
                            err=WSAGetLastError();
                        if(!err) err=_WSAEUNKNOWN;
                    }
                    --c; t-=(tm!=0); _poll_del(lp,i,err);
                }else if(tm){
                    if(tm<=now){
                        --t; _poll_del(lp,i,WSAETIMEDOUT);
                    }else if(tm<lp->abstime)
                        lp->abstime=tm;
                }
            }

            if( (t+=lp->timers) ){
                lp->timers=0;
                timeout=lp->abstime-_poll_time();
                timeout*=(timeout>0)*1000;
            }else timeout=-1;

        }else{
            if(lp->count>1 && WSAGetLastError()!=WSAEINTR){
                const struct pollcb * const f=lp->cb+(--lp->count);
                t-=(f->t!=0); f->f(WSAENOBUFS,f->a);
            }
            timeout=(t?1000:-1);
        }
    }
_exit_mark:
    _poll_close(lp,sp);
}

int poll_recv(void * const s,void(* const f)(int,void*),void * const a){
    return _poll_req(s,POLLIN,f,a,0);
}

int poll_recv_tm(void * const s,void(* const f)(int,void*),void * const a,const unsigned int t){
    return _poll_req(s,POLLIN,f,a,_poll_time()+t);
}

int poll_send(void * const s,void(* const f)(int,void*),void * const a){
    return _poll_req(s,POLLOUT,f,a,0);
}

int poll_send_tm(void * const s,void(* const f)(int,void*),void * const a,const unsigned int t){
    return _poll_req(s,POLLOUT,f,a,_poll_time()+t);
}

int poll_both(void * const s,void(* const f)(int,void*),void * const a){
    return _poll_req(s,POLLIN|POLLOUT,f,a,0);
}

int poll_both_tm(void * const s,void(* const f)(int,void*),void * const a,const unsigned int t){
    return _poll_req(s,POLLIN|POLLOUT,f,a,_poll_time()+t);
}


/* ------------------- useful things --------------------- */

static unsigned int _ip2dec(unsigned int c){
    return ((c-='0')<10 ? c : 31);
}

static unsigned int _ip2oct(unsigned int c){
    return ((c-='0')<8 ? c : 31);
}

static unsigned int _ip2hex(const unsigned int x){
    unsigned int c;
    return ( (c=x-'0')<10 ? c : (((c=x-'a')<6 || (c=x-'A')<6) ? c+10 : 31) );
}

static int _ip2sys(const char * const s){
    return s[0]=='0' ? (s[1]!='x' && s[1]!='X') : 2;
}

#define _IP_COMPONENT(_f_,_symb_, _op_, _limit_) do{ const unsigned int d=_ip2 ## _f_ (*s);\
    if(d==31) break; \
    x=(_op_)+d; _limit_\
    ++s; }while(++c!=_symb_)

static int _ip2net4(const char *s,unsigned char * const p){
    unsigned int i;
    for(i=0;;++i,++s){
        unsigned int x=0, c=0;
        switch(_ip2sys(s)){
            case 0: s+=2; _IP_COMPONENT(hex,2,x<<4,/* NONE */); break;
            case 1: _IP_COMPONENT(oct,4,x<<3,if(x>255) return 0;); break;
            case 2: _IP_COMPONENT(dec,3,x*10,if(x>255) return 0;); break;
        }
        if(!c) return 0;
        p[i]=x;
        if(i==3 || *s!='.') break;
    }
    if(*s) return 0;
    for(p[3]=p[i];i!=3;++i) p[i]=0;
    return 4;
}

static int _ip2net6(const char *s,unsigned char *const p){
    unsigned int i, skip;
    if(s[0]==':' && s[1]==':'){
        skip=0;
        if(!*(s+=2)){ i=-1; goto _mark; }
    }else skip=31;

    for(i=0;;++i,++s){
        unsigned int x=0, c=0;
        _IP_COMPONENT(hex,4,x<<4,/* NONE */);
        if(!c) return 0;
        {const unsigned int k=i<<1; p[k]=x>>8; p[k+1]=x&255;}
        if(i==7) break;

        if(*s==':'){
            if(s[1]==':'){
                if(skip!=31) return 0;
                skip=i+1;
                if(!(++s)[1]) goto _mark;
            }
            continue;
        }else if(*s=='.' || *s=='x' || *s=='X') s-=c, skip|=32;
        break;
    }
    if(skip & 32){
        if(skip==(31|32) && i!=6) return 0;
        if(!_ip2net4(s,p+(i<<1))) return 0;
        skip&=~32; ++i; goto _mark;
    }
    if(*s) return 0;
_mark:
    if(skip==31){
        if(i!=7) return 0;
    }else{
        if(i==7) return 0;
        {unsigned int x=(7-i)<<1, c=(i-skip+1)<<1;
        unsigned char * const src=p+(skip<<1), * const dst=src+x;
        while(c--) dst[c]=src[c];
        while(x) src[--x]=0;}
    }
    return 16;
}

int ip2net(const int ver,const char * const ip,unsigned char addr[16 / 4]){
    switch(ver){
        case 0: case 4:
             if(_ip2net4(ip,addr)) return 4;
             if(ver) break;
        case 6: return _ip2net6(ip,addr);
    }
    return 0;
}

#define _CALL_BODY(_c_,_act_) {do{ const int b=_c_; if(b==SOCKET_ERROR){if(WSAGetLastError()==WSAEINTR){continue;} return 0;} if(!b){return !c;} _act_ }while(c); return 1;}
static int _recv_trash(SOCKET s,char *p,unsigned int d,unsigned int c) _CALL_BODY(recv(s,p,d,MSG_NOSIGNAL),c-=b;)
static int _recv_exact(SOCKET s,char *p,unsigned int c) _CALL_BODY(recv(s,p,c,MSG_NOSIGNAL),c-=b; p+=b;);
static int _send_all(SOCKET s,const char *p,unsigned int c) _CALL_BODY(send(s,p,c,MSG_NOSIGNAL),c-=b; p+=b;);
#undef _CALL_BODY

struct _dns_header{
    unsigned char i[2], f[2], qdc[2], anc[2], nsc[2], arc[2];
};

static char *_dns_parse_request(const char *s,char *p){
    unsigned int b=0;
    for(*p=*s;*p;){
        char * const c=p;
        unsigned int l=0;
        do{
            *(++p)=*(s++);
            if(++b==508 || ++l==65) return NULL;
        }while(*p && *p!='.');
        if( !(*c=l-1) ) p=c;
    }
    return b<2 ? NULL : p;
}

int DNS_request(void * const _s,const int family,const char *host){
    if(_s && host){
        char *p;
        SOCKET s=*(SOCKET*)_s;
        int st=SOCK_DGRAM;
        struct{char l[2];struct _dns_header h; unsigned char data[512];}req;
        if(_poll_getopt(s,SO_TYPE,&st,sizeof(st))==SOCKET_ERROR)
            return SOCKET_ERROR;
        if( (p=_dns_parse_request(host,(char*)req.data)) ){
            unsigned int c, i, l, af[2];
            #define _SET_SHORT(_n_,_0_,_1_) req.h._n_[0]=(_0_); req.h._n_[1]=(_1_)
            if(family==AF_INET){i=1; af[0]=1; _SET_SHORT(i,0xdb,0x41);}
            #ifdef AF_INET6
            else if(family==AF_INET6){i=1; af[0]=28; _SET_SHORT(i,0xdb,0x40);}
            #endif
            #ifdef AF_UNSPEC
            else if(family==AF_UNSPEC){i=2; af[0]=28; af[1]=1; _SET_SHORT(i,0xdb,0x42);}
            #endif
            else{WSASetLastError(WSAEAFNOSUPPORT); return SOCKET_ERROR;}
            _SET_SHORT(f,0x01,0x00);
            _SET_SHORT(qdc,0,1);
            _SET_SHORT(anc,0,0);
            _SET_SHORT(nsc,0,0);
            _SET_SHORT(arc,0,0);
            #undef _SET_SHORT
            l=(size_t)(p-(char*)&req)+5;
            req.l[0]=l>>8; req.l[1]=l&255;
            p[1]=p[3]=0; p[4]=1;
            if(st==SOCK_DGRAM) host=req.l+2; else host=req.l, l+=2;
            for(c=0;i--;){
                req.h.i[1]+=i; p[2]=af[i];
                c+=_send_all(s,host,l);
            }
            return c;
        }
    }
    WSASetLastError(WSAEINVAL);
    return SOCKET_ERROR;
}

static unsigned int _dns_parse_answer(struct _dns_header * const h,struct netaddr * const a,const unsigned int size){
    unsigned int count=0;
    if(h->i[0]==0xdb && (h->i[1]&~0x03)==0x40 && !(h->f[1] & 15) && (h->anc[0]|h->anc[1])){
        const unsigned char *p=(const unsigned char*)(h+1);
        unsigned int i;
        for(i=256*h->qdc[0]+h->qdc[1];i;--i,p+=5)
            while(*p) p+=(*p)+1;
        for(i=256*h->anc[0]+h->anc[1];i && count<size;--i){
            if((*p & 0xC0)==0xC0) ++p;
            else while(*p) p+=(*p)+1;
            {union addr{
                struct{char _[10];}buf;
                struct{unsigned short t; char _[6]; unsigned short l;}ip;
            }addr={((union addr*)++p)->buf}; p+=10;
            d2host(&addr.ip.t);
            d2host(&addr.ip.l);
            if((addr.ip.t==1 && addr.ip.l==4) || (addr.ip.t==28 && addr.ip.l==16)){
                memcpy(a[count].ip,p,(a[count].len=addr.ip.l));
                ++count;
            }
            p+=addr.ip.l;}
        }
    }
    return count;
}

int DNS_response(void * const _s,struct netaddr * const a,const unsigned int size){
    if(_s && a){
        struct{ struct _dns_header h; unsigned char data[1024]; }_res, *res=&_res;
        SOCKET s=*(SOCKET*)_s;
        int st=SOCK_DGRAM, bytes=sizeof(*res);
        if(_poll_getopt(s,SO_TYPE,&st,sizeof(st))==SOCKET_ERROR)
            return SOCKET_ERROR;
        if(st==SOCK_STREAM){
            unsigned short sz;
            if(!_recv_exact(s,(char*)&sz,2)) return 0;
            d2host(&sz); bytes=sz;
            if( (unsigned int)bytes>sizeof(res) && !((*(void**)&res)=malloc(bytes)) ){
                _recv_trash(s,(char*)&_res,sizeof(_res),bytes); return 0;
            }
            if(!_recv_exact(s,(char*)res,bytes)) return 0;
        }else if(st==SOCK_DGRAM){
            bytes=recv(s,(char*)res,bytes,MSG_NOSIGNAL);
            if(bytes==SOCKET_ERROR) return SOCKET_ERROR;
        }else{WSASetLastError(WSAEINVAL); return SOCKET_ERROR;}
        if(bytes>11){
            st=(int)_dns_parse_answer(&res->h,a,size);
            if(res!=&_res){free(res);} return st;
        }return 0;
    }else WSASetLastError(WSAEINVAL);
    return SOCKET_ERROR;
}
