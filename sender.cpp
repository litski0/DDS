#include <iostream>
#include <cstring>      
#include <sys/types.h>  
#include <sys/socket.h>  
#include <netdb.h>       
#include <unistd.h>
#include <fcntl.h>
#include <chrono>

// understanding the calss for multicasting 

//1. getaddrinfo(node , service, hints, res);
    
    // node :
        // could be anything IPV4,IPv6, "www.example.com" , "NULL"
    
    // service : 
        // port number , or anything of string mentioned in your "/etc/services" 

    // for this you wound require addrinfo hints, *res
        // setup hints with ai_family ,  ai_socktype ai_flags;
    
    //would

//2. socket(res->ai_family,res->ai_socktype,res->ai_protocol ) [This would create the endpoint]
    // this requires res which was populated by getaddrinfo
    
//3. socktopt(sockfd,level,type, the custom value struct pointer, the custom value structs' size )

    // level: Operates on different level Socket_layer, ip layer ,etc . .

    // type: the type configuration you are setting 

    // value : the struct contianing your desired values for the configuration you are changing

    // size : the sizeof struct you passed in value , since you are passing it as a void * ;


//4A. connect (sockfd, res->ai_addr, res->ai_addrlen ) [If you want to connect to a server, automatically binds]

//4B. listen(sockfd, backlog) [When you are the server] [for this you would require bind]

//4B. accept(sockfd , (struct sockaddr *)&their_addr, &addr_size)   [struct sockaddr_storage their_addr; socklen_t addr_size;]

//5. bind()
    // socket returns a number which is file descriptor , to identifythe socket which we create

//6A. send() and recv()

//6B. sendto() and recvfrom()

//7. close()




#define MULTICAST_PORT_NUMBER "7400"
#define MULTICAST_IP_ADDR "239.255.0.1"



#define UNICAST_PORT_NUMBER "7411"
#define UNICAST_IP_ADDR ""


#define STATE_MULTICAST 0
#define STATE_UNICAST 1


auto now = []() {
        auto duration = std::chrono::steady_clock::now().time_since_epoch();
        return std::chrono::duration<double>(duration).count();
    };



class Sender{
public:
    u_char ttl;
private:
    int status;
    int sockfd;
    struct addrinfo hints;
    struct addrinfo *servinfo,*p;
  
    int numbytes;

public:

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
                perror("sender: socket");
                continue;
            }

            int yes=1;

            configure_socket(SOL_SOCKET,SO_REUSEADDR,&yes,sizeof(yes));

            if( bind(sockfd,p->ai_addr, p->ai_addrlen)==-1){
                close(sockfd);
                perror("sender : bind");
                continue;

            }

            break;

        }
        if (p == NULL){
            std::cerr << "sender : couldnt bind socket \n";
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

    int send_msg(std::string msg){
        return sendto(this->sockfd,msg.c_str(),msg.size()+1,0,p->ai_addr,p->ai_addrlen);
    }

    Sender(int hint_family,int hint_socktype,int hint_flags,std::string gai_ip, std::string gai_port){
        
        init_hints(hint_family,hint_socktype,hint_flags);
        init_gai(gai_ip,gai_port);
        init_socket();
        std::cout<<"Initialision Successfull \n";

    }

    ~Sender(){
        close(sockfd);
        freeaddrinfo(this->servinfo);
       
    }

};



int main (void){
    Sender multicaster(AF_UNSPEC,SOCK_DGRAM,AI_PASSIVE,MULTICAST_IP_ADDR,MULTICAST_PORT_NUMBER);
    
    multicaster.ttl=1;

    multicaster.configure_socket(IPPROTO_IP,IP_MULTICAST_TTL,&multicaster.ttl,sizeof(multicaster.ttl));

    Sender unicaster(AF_UNSPEC,SOCK_DGRAM,AI_PASSIVE,UNICAST_IP_ADDR,UNICAST_PORT_NUMBER);

    int state= STATE_MULTICAST;

    auto start_time = now();
    auto end_time = start_time-2;

    
    while(true){
        if(state==STATE_MULTICAST){
            
            
            auto current_time=now();

            if(current_time>end_time){
                multicaster.send_msg("Hello World");
                std::cout<<"Sent a msg \n";
                end_time=now()+2;
            }
        }
        else if (state == STATE_UNICAST){

        }
    }
}



