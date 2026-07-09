#include <iostream>
#include <cstring>       
#include <sys/types.h>    
#include <sys/socket.h>   
#include <netdb.h>       
#include <unistd.h>
#include <fcntl.h>
#include <netinet/in.h> 
#include <arpa/inet.h>
#include <chrono>

#define MUTLICAST_PORT_NUMBER "7400"
#define MULTICAST_IP_ADDR "239.255.0.1"
#define MAXBUFLEN 30

#define UNICAST_PORT_NUMBER "7412"
#define UNICAST_IP_ADDR "192.168.1.14"

#define TOPIC_NAME "Hello_World"

#define STATE_MULTICAST_RECV 0 
#define STATE_MULTICAST_SEND 1 
#define STATE_UNICAST_RECV 2
#define STATE_UNICAST_SEND 3

auto now = []() {
        auto duration = std::chrono::steady_clock::now().time_since_epoch();
        return std::chrono::duration<double>(duration).count();
    };



class Receiver{

private:
    int sockfd;
    int status;
    struct addrinfo hints,*servinfo,*p;

    struct ip_mreq mreq;

    socklen_t their_addr_len;


    
public: 

    char s [INET6_ADDRSTRLEN];
    char buf [MAXBUFLEN];
    std::string tp;
    struct sockaddr_storage their_addr; //sockaddr_storage = universal way of storing data supports sockaddr_in , sockaddr_in6 sockaddr_unix;
    struct addrinfo dest_hints,*dest_struct;


    int numbytes;


    

    void *get_in_addr(struct sockaddr_storage *sa){
        if (sa->ss_family == AF_INET) {
            return &(((struct sockaddr_in*)sa)->sin_addr);
        }

        return &(((struct sockaddr_in6*)sa)->sin6_addr);
    }
    
    void init_hints(int family,int socktype,int flags){
        memset(&hints,0,sizeof(hints));
        hints.ai_family=family;
        hints.ai_socktype=socktype;
        hints.ai_flags=flags;

    }

    int init_gai(std::string ip_adr="", std::string port_num="7400" ){
            
            const char * ip_adr_cstr;
            if(ip_adr==""){
                ip_adr_cstr=NULL;
            }else{
                ip_adr_cstr=ip_adr.c_str();
            }
               
        return getaddrinfo(ip_adr_cstr,port_num.c_str(),&this->hints,&this->servinfo);
    }



    int init_socket(){

        for(p=servinfo;p!=NULL;p=p->ai_next){

            if( (sockfd=socket(p->ai_family,p->ai_socktype,p->ai_protocol))==-1 ){
                perror("recv: socket");
                continue;
            }

            int yes=1;

            configure_socket(SOL_SOCKET,SO_REUSEADDR,&yes,sizeof(yes));

            if( bind(sockfd,p->ai_addr, p->ai_addrlen)==-1){
                close(sockfd);
                perror("recv : bind");
                continue;

            }

            break;

        }
        if (p == NULL){
            std::cerr << "recv : couldnt bind socket \n";
            return -1;
        }

        return 0;

    }


    void configure_socket(int level , int opname, void* conf, int conf_size){
        int res = setsockopt(sockfd,level,opname,conf,conf_size);
        if(res == -1){
            perror("setsockopt failed");
        }
    }

    void configure_socket_multicast_add(){
        mreq.imr_multiaddr = ((struct sockaddr_in*)p->ai_addr)->sin_addr;  
        mreq.imr_interface.s_addr= htonl(INADDR_ANY);
        configure_socket(IPPROTO_IP,IP_ADD_MEMBERSHIP,&this->mreq,sizeof(this->mreq));
        
    }

    void receive_msg(){
        their_addr_len = sizeof(their_addr);
        numbytes = recvfrom(sockfd,buf,MAXBUFLEN-1,0,(struct sockaddr*)&their_addr,&their_addr_len);
        buf[numbytes]='\0';
        inet_ntop(their_addr.ss_family, get_in_addr(&their_addr),s , sizeof(s) );

        std::cout<<"Bytes Recieved: "<<numbytes<<"\n";
        std::cout<<"Msg: "<<buf<<"\n";
        std::cout<<"Msg sender's IP: " << s <<"\n\n\n\n";


    }


    int send_msg(std::string msg){
        numbytes= sendto(this->sockfd,msg.c_str(),msg.size()+1,0,this->dest_struct->ai_addr,this->dest_struct->ai_addrlen);
        return numbytes;
    }

    void create_dest_struct(std::string ip, std::string port_number){
        memset(&this->dest_hints,0,sizeof(dest_hints));
        getaddrinfo(ip.c_str(),port_number.c_str(),&dest_hints,&dest_struct);
    }

    Receiver(int hint_family,int hint_socktype,int hint_flags,std::string gai_ip, std::string gai_port){


        init_hints(hint_family,hint_socktype,hint_flags);
        init_gai(gai_ip,gai_port);
        init_socket();
        std::cout<<"Initialision Successfull \n";


    }

    ~Receiver(){
        close(sockfd);
        freeaddrinfo(servinfo);
    }



};

int main(){
    Receiver multicaster(AF_UNSPEC,SOCK_DGRAM,AI_PASSIVE,MULTICAST_IP_ADDR,MUTLICAST_PORT_NUMBER);
    multicaster.configure_socket_multicast_add();


    Receiver unicaster(AF_UNSPEC,SOCK_DGRAM,AI_PASSIVE,UNICAST_IP_ADDR,UNICAST_PORT_NUMBER);

    int state= STATE_MULTICAST_RECV;

    auto start_time = now();
    auto end_time = start_time-2;
    std::string topic_name="";
    std::string port_number="-1";
    std::string ip_number="";
    while(true){
        // if(state==STATE_MULTICAST){
            if(now()>end_time){
                std::cout<<"state: "<<state<<"\n";
               

                // multicast receive
                if(state==STATE_MULTICAST_RECV){
                multicaster.receive_msg();
                std::string multicast_msg(multicaster.buf);
                int ind = multicast_msg.find("/");
                topic_name= multicast_msg.substr(0,ind);
                std::string ip_port_number = multicast_msg.substr(ind+1);
                ind = ip_port_number.find("/");
                ip_number=ip_port_number.substr(0,ind);
                port_number=ip_port_number.substr(ind+1);


                state=STATE_UNICAST_SEND;
                // unicast sending its port and ip 
                }
                if(state==STATE_UNICAST_SEND){
                    if(topic_name==TOPIC_NAME){
                        unicaster.create_dest_struct(ip_number,port_number);
                        unicaster.send_msg(TOPIC_NAME "/" UNICAST_IP_ADDR "/" UNICAST_PORT_NUMBER);
                        state=STATE_UNICAST_RECV;
                    }
                }

                if(state==STATE_UNICAST_RECV){
                    unicaster.receive_msg();
                }


                end_time=now()+2;
            }
        

    }

}