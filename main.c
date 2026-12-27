#include <time.h>
#include <stdio.h>
#include <string.h>
#include <pthread.h>

#include "poll_ext.c"

void test_ip2net(void){

    #define IP4(ip,...)       {"IP4(" ip ")", ip, 4, 0, __VA_ARGS__}
    #define IP6(ip,...)       {"IP6(" ip ")", ip, 16, 0, __VA_ARGS__ }
    #define INVALID(ip,...)   {"INVALID(" ip ")", ip, 0, __VA_ARGS__ }
    #define IP4_ONLY(ip,...)  {"IP4_ONLY(" ip ")", ip, 4, 4, __VA_ARGS__ }
    #define IP6_ONLY(ip,...)  {"IP6__ONLY(" ip ")", ip, 16, 6, __VA_ARGS__ }
    #define BAD4(ip,...)      {"BAD4(" ip ")", ip, 0, 4, __VA_ARGS__ }
    #define BAD6(ip,...)      {"BAD6(" ip ")", ip, 0, 6, __VA_ARGS__}

    const struct{
        const char * const id, * const ip;
        unsigned char await_len, ver, addr[16];
    } l[]={

    /* IPv4: полные адреса */
        IP4("0.0.0.0", {0,0,0,0}),
        IP4("0.0.0.1", {0,0,0,1}),
        IP4("0.0.0.255", {0,0,0,255}),
        IP4("0.0.1.0", {0,0,1,0}),
        IP4("0.1.0.0", {0,1,0,0}),
        IP4("1.0.0.0", {1,0,0,0}),
        IP4("255.255.255.255", {255,255,255,255}),
        IP4("255.255.255.254", {255,255,255,254}),
        IP4("127.0.0.1", {127,0,0,1}),
        IP4("192.168.0.1", {192,168,0,1}),
        IP4("192.168.1.1", {192,168,1,1}),
        IP4("10.0.0.1", {10,0,0,1}),
        IP4("172.16.0.1", {172,16,0,1}),
        IP4("169.254.1.1", {169,254,1,1}),
        IP4("224.0.0.1", {224,0,0,1}),
        IP4("240.0.0.1", {240,0,0,1}),
        IP4("1.2.3.4", {1,2,3,4}),
        IP4("8.8.8.8", {8,8,8,8}),
        IP4("100.64.0.1", {100,64,0,1}),
        IP4("192.0.2.1", {192,0,2,1}),
        IP4("198.51.100.1", {198,51,100,1}),
        IP4("203.0.113.1", {203,0,113,1}),

    /* IPv4: один компонент */
        IP4("0", {0,0,0,0}),
        IP4("1", {0,0,0,1}),
        IP4("2", {0,0,0,2}),
        IP4("127", {0,0,0,127}),
        IP4("128", {0,0,0,128}),
        IP4("254", {0,0,0,254}),
        IP4("255", {0,0,0,255}),

    /* IPv4: два компонента */
        IP4("0.0", {0,0,0,0}),
        IP4("1.0", {1,0,0,0}),
        IP4("1.2", {1,0,0,2}),
        IP4("127.1", {127,0,0,1}),
        IP4("192.168", {192,0,0,168}),
        IP4("255.255", {255,0,0,255}),

    /* IPv4: три компонента */
        IP4("0.0.0", {0,0,0,0}),
        IP4("1.2.0", {1,2,0,0}),
        IP4("1.2.3", {1,2,0,3}),
        IP4("127.0.0", {127,0,0,0}),
        IP4("192.168.1", {192,168,0,1}),
        IP4("255.255.255", {255,255,0,255}),

    /* IPv4: ведущие нули */
        IP4("00", {0,0,0,0}),
        IP4("000", {0,0,0,0}),
        IP4("01", {0,0,0,1}),
        IP4("001", {0,0,0,1}),
        IP4("01.02", {1,0,0,2}),
        IP4("001.002", {1,0,0,2}),
        IP4("01.02.03", {1,2,0,3}),
        IP4("001.002.003", {1,2,0,3}),
        IP4("01.02.03.04", {1,2,3,4}),
        IP4("001.002.003.004", {1,2,3,4}),
        IP4("000.000.000.000", {0,0,0,0}),

    /* IPv4: некорректные значения */
        INVALID(""),
        INVALID(" "),
        INVALID("hello"),
        INVALID("."),
        INVALID(".."),
        INVALID("..."),
        INVALID(".1"),
        INVALID("1."),
        INVALID("1..2"),
        INVALID("1.2."),
        INVALID(".1.2"),
        INVALID("1.2..3"),
        INVALID("1.2.3."),
        INVALID("1.2.3.4.5"),
        INVALID("1.2.3.4.5.6"),
        INVALID("256"),
        INVALID("256.1"),
        INVALID("1.256"),
        INVALID("1.2.256"),
        INVALID("1.2.3.256"),
        INVALID("999.999.999.999"),
        INVALID("-1"),
        INVALID("-1.2"),
        INVALID("1.-2"),
        INVALID("+1"),
        INVALID("1.+2"),
        INVALID("1.2.3.a"),
        INVALID("1.2.3.4 "),
        INVALID(" 1.2.3.4"),
        INVALID("1.2.3.4\n"),
        INVALID("1.2.3.4:80"),
        INVALID("1.2.3.4/24"),

    /* IPv6: полные адреса */
        IP6("::", {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}),
        IP6("::1", {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1}),
        IP6("1::", {0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0}),
        IP6("2001:db8::1", {32,1,13,184,0,0,0,0,0,0,0,0,0,0,0,1}),
        IP6("2001:db8:0:0:0:0:0:1", {32,1,13,184,0,0,0,0,0,0,0,0,0,0,0,1}),
        IP6("fe80::1", {254,128,0,0,0,0,0,0,0,0,0,0,0,0,0,1}),
        IP6("fe80::1234:5678", {254,128,0,0,0,0,0,0,0,0,0,0,18,52,86,120}),
        IP6("2001:4860:4860::8888", {32,1,72,96,72,96,0,0,0,0,0,0,0,0,136,136}),
        IP6("2001:4860:4860::8844", {32,1,72,96,72,96,0,0,0,0,0,0,0,0,136,68}),
        IP6("ffff:ffff:ffff:ffff:ffff:ffff:ffff:ffff", {255,255,255,255,255,255,255,255,255,255,255,255,255,255,255,255}),
        IP6("1:2:3:4:5:6:7:8", {0,1,0,2,0,3,0,4,0,5,0,6,0,7,0,8}),
        IP6("abcd:ef01:2345:6789:abcd:ef01:2345:6789", {171,205,239,1,35,69,103,137,171,205,239,1,35,69,103,137}),
        IP6("2001:db8:abcd:1234::1", {32,1,13,184,171,205,18,52,0,0,0,0,0,0,0,1}),
        IP6("2001:db8:abcd:1234:ffff:ffff:ffff:ffff", {32,1,13,184,171,205,18,52,255,255,255,255,255,255,255,255}),

    /* IPv6: сокращённые формы */
        IP6("::2", {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,2}),
        IP6("::ffff", {0,0,0,0,0,0,0,0,0,0,0,0,0,0,255,255}),
        IP6("1::1", {0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,1}),
        IP6("1:2::", {0,1,0,2,0,0,0,0,0,0,0,0,0,0,0,0}),
        IP6("1:2:3::", {0,1,0,2,0,3,0,0,0,0,0,0,0,0,0,0}),
        IP6("1:2:3:4::", {0,1,0,2,0,3,0,4,0,0,0,0,0,0,0,0}),
        IP6("1:2:3:4:5::", {0,1,0,2,0,3,0,4,0,5,0,0,0,0,0,0}),
        IP6("1:2:3:4:5:6::", {0,1,0,2,0,3,0,4,0,5,0,6,0,0,0,0}),
        IP6("1:2:3:4:5:6:7::", {0,1,0,2,0,3,0,4,0,5,0,6,0,7,0,0}),
        IP6("::1:2:3:4:5:6:7", {0,0,0,1,0,2,0,3,0,4,0,5,0,6,0,7}),
        IP6("::ffff:192.168.1.1", {0,0,0,0,0,0,0,0,0,0,255,255,192,168,1,1}),
        IP6("::192.168.1.1", {0,0,0,0,0,0,0,0,0,0,0,0,192,168,1,1}),
        IP6("2001:db8::192.168.1.1", {32,1,13,184,0,0,0,0,0,0,0,0,192,168,1,1}),
        IP6("2001:db8:0:1:2:3:4:5", {32,1,13,184,0,0,0,1,0,2,0,3,0,4,0,5}),

    /* IPv6: некорректные */
        INVALID(":::"),
        INVALID("::::"),
        INVALID("1::2::3"),
        INVALID("2001:db8::gg"),
        INVALID("2001:db8::xyz"),
        INVALID("12345::1"),
        INVALID("1:2:3:4:5:6:7:8:9"),
        INVALID("1:2:3:4:5:6:7"),
        INVALID("1:2:3:4:5:6:7:8:9:10"),
        INVALID(":1:2:3:4:5:6:7"),
        INVALID("1:2:3:4:5:6:7:"),
        INVALID("2001:db8::1 "),
        INVALID(" 2001:db8::1"),
        INVALID("2001::db8::1"),
        INVALID("2001:db8:::1"),
        INVALID("2001:db8::1::"),
        INVALID("1:2:3:4:5:6:7:8:9:"),
        INVALID("gggg::1"),
        INVALID("2001:db8::fffff"),

    /* Принудительный IPv4 */
        IP4_ONLY("192.168.1.1", {192,168,1,1}),
        IP4_ONLY("8.8.8.8", {8,8,8,8}),
        IP4_ONLY("255.255.255.255", {255,255,255,255}),
        IP4_ONLY("1", {0,0,0,1}),
        IP4_ONLY("1.2", {1,0,0,2}),
        IP4_ONLY("1.2.3", {1,2,0,3}),
        IP4_ONLY("1.2.3.4", {1,2,3,4}),
        BAD4("2001:db8::1"),
        BAD4("::1"),
        BAD4("hello"),
        BAD4("256.1.1.1"),

    /* Принудительный IPv6 */
        IP6_ONLY("2001:db8::1", {32,1,13,184,0,0,0,0,0,0,0,0,0,0,0,1}),
        IP6_ONLY("::1", {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,1}),
        IP6_ONLY("::", {0,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}),
        IP6_ONLY("fe80::1", {254,128,0,0,0,0,0,0,0,0,0,0,0,0,0,1}),
        BAD6("192.168.1.1"),
        BAD6("8.8.8.8"),
        BAD6("1"),
        BAD6("1.2"),
        BAD6("1.2.3"),
        BAD6("hello"),
        BAD6("2001:db8::gg"),

    /* Дополнительные смешанные проверки */
        INVALID("192.168.1.1:80"),
        INVALID("[::1]"),
        INVALID("::1%lo"),
        INVALID("fe80::1%eth0"),
        INVALID("192.168.1.1/24"),
        INVALID("2001:db8::1/64"),

    /* конец */
        {NULL}

    }, *i=l;
    unsigned int passed=0, failed=0;
    unsigned char addr[16];

    for(;i->ip;++i){
        const unsigned char len=ip2net(i->ver,i->ip,addr);
        if(len==i->await_len && !memcmp(addr,i->addr,len))
            ++passed;
        else{
            ++failed;
            printf("[FAIL] %s ver=%u expected=%u got=%u\n",
                   i->id, i->ver,
                   i->await_len, len);
        }
    }
    printf("\nip2net: %u/%u passed\n",passed,passed+failed);
}





#ifdef _WIN32
#include <ws2tcpip.h>
    #define TIMEOUT WSAETIMEDOUT
#else
#include <netinet/in.h>
extern int inet_pton(int,const char*,void*);
   #define TIMEOUT ETIMEDOUT
#endif


#define make_addr4(_s_,_p_,_a_,_l_) do{\
    struct sockaddr_in * const _x_=(struct sockaddr_in*)(_a_);\
    _x_->sin_family=AF_INET; _x_->sin_port=(_p_); d2net(&_x_->sin_port);\
    *(_l_)=((!(_s_) || ip2net(4,(_s_),(unsigned char*)&_x_->sin_addr))?sizeof(*_x_):0);\
}while(0)

#define make_addr6(_s_,_p_,_a_,_l_) do{\
    struct sockaddr_in6 * const _x_=(struct sockaddr_in6*)(_a_);\
    _x_->sin6_family=AF_INET6; _x_->sin6_port=(_p_); d2net(&_x_->sin6_port);\
    *(_l_)=((!(_s_) || ip2net(6,(_s_),(unsigned char*)&_x_->sin6_addr))?sizeof(*_x_):0);\
}while(0)



void sleepf(double sec){
    struct timespec t={(time_t)sec,0}; t.tv_nsec=(sec-t.tv_sec)*1000000000;
    while(nanosleep(&t,&t));
}

static void on_init(int err,void *arg){
    int *x=(int*)arg;
    x[1]=err; x[0]=0;
}

static int waiting=0;

struct statemachine{
    int state, err;
    SOCKET s;
};

static void smcallback(int err,void *arg){
    struct statemachine * const m=(struct statemachine *)arg;
    m->err=err;
    waiting=0;
}

int statemachine(struct statemachine * const m){
    switch(m->state){
        case 0:{
            struct sockaddr_in a; int l;
            printf("state=%d\n",m->state);

            if( (m->s=socket(AF_INET,SOCK_DGRAM,0))==INVALID_SOCKET){
                printf("\tDNS socket err\n");
                return -1;
            }

            make_addr4("8.8.8.8",53,&a,&l);
            connect(m->s,(struct sockaddr*)&a,l);

            if(DNS_request(&m->s,AF_INET,"httpbin.org")!=1){
                closesocket(m->s);
                printf("\tDNS request err\n");
                return -1;
            }
            m->state=1;
            poll_recv_tm(&m->s,smcallback,m,10);
            return 0;
        }
        case 1:{
            struct sockaddr_in a; int l;
            printf("state=%d\n",m->state);
            if(m->err==TIMEOUT){
                closesocket(m->s);
                printf("\tDNS timeout\n");
                return -1;
            }
            if(DNS_response(&m->s,(struct netaddr*)(((char*)&a.sin_addr)-1),1)!=1){
                closesocket(m->s);
                printf("\tDNS response err\n");
                return -1;
            }
            closesocket(m->s);
            if( (m->s=socket(AF_INET,SOCK_STREAM,0))==INVALID_SOCKET){
                printf("\tclient socket err\n");
                return -1;
            }
            socket_mode(&m->s,0);

            make_addr4(NULL,80,&a,&l);
            connect(m->s,(struct sockaddr*)&a,l);

            m->state=2;
            poll_both_tm(&m->s,smcallback,m,10);
            return 0;
        }
        case 2:{
            const char *req = "GET /delay/5 HTTP/1.1\r\nHost: httpbin.org\r\nConnection: close\r\n\r\n";
            printf("state=%d\n",m->state);
            if(m->err==TIMEOUT){
                closesocket(m->s);
                printf("\tconnect timeout\n");
                return -1;
            }
            send(m->s,req,strlen(req),MSG_NOSIGNAL);
            m->state=3;
        }
        case 3:{
            char buf[4096]; int c;
            printf("state=%d\n",m->state);
            if(m->err==TIMEOUT){
                closesocket(m->s);
                printf("\trecv timeout\n");
                return -1;
            }
            c=recv(m->s,buf,sizeof(buf),0);
            printf("\trecv %d\n",c);
            if(c==SOCKET_ERROR){
                poll_recv_tm(&m->s,smcallback,m,10); return 0;
            }
            buf[c]=0; printf("\n\n\"%s\"\n\n",buf);
            closesocket(m->s);
        }break;
    }
    return 1;
}

int main(){
    pthread_t t;
    int i=0;

    if(0){
        test_ip2net();
        return 0;
    }

    {
        int sync[2]={1,0};
        struct poll_loop cfg={
            .init=on_init,
            .iarg=sync
        };
        if(!pthread_create(&t,NULL,(void*(*)(void*))poll_loop,&cfg)){
            while(sync[0]) sleepf(0.01);
            if(sync[1]){
                printf("loop error %d\n",sync[1]);
                pthread_join(t,NULL);
            }else i=1;
        }
    }

    if(i){
        struct statemachine m={0,0};
        int ret=0;
        while(!ret){
            unsigned int sleepcnt=0;
            while(waiting){sleepf(0.1); printf("\r... wait %f sec",++sleepcnt*0.1); fflush(stdout);}
            printf("\n");
            waiting=1;
            ret=statemachine(&m);
        }
        printf("%s\n",ret==1?"ok":"fail");
        poll_unloop(0);
        pthread_join(t,NULL);
    }
    poll_cleanup();
    return 0;
}

