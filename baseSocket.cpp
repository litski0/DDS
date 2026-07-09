
//TODO: need to add preproccesor flag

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



#include <sys/poll.h>
#include <vector>

#define MULTICAST_PORT_NUMBER "7400"
#define MULTICAST_IP_ADDR "239.255.0.1"

#include "serialize.cpp"

//the time function ,turn

auto now = []() {
        auto duration = std::chrono::steady_clock::now().time_since_epoch();
        return std::chrono::duration<double>(duration).count();
    };


//enum for whether the socket is unicast or multicast
enum sockType{
        MULTICAST,
        UNICAST
    };



class BaseSocket{


public: 
// Macros Converted to Static COnstexpr
    static constexpr size_t MAXBUFLEN=30; // maximum buffer length 
    static constexpr size_t FD_COUNT=2; // number of file descriptor would be 2 (multicast,unicast)
    static constexpr size_t POLL_TIMEOUT=2; // number of second to refresh poll
    static std::string topicName; // the name of the topic


     // Prereq for poll
    int fds_index;  // the index value of the file descriptor stored in "std::vector<int> Sender::fds"
    static struct  pollfd ufds[FD_COUNT]; // basic poll struct
    static std::vector<int>fds; // storing the active fds
    static std::vector<int> pollin_happend; // result of pollin
    static std::vector<int> pollout_happend; // result of pollout

protected:




    
    // Basic Variables for each object
    int sockfd; // file descriptor value
    struct addrinfo hints; // hints for gai
    struct addrinfo *servinfo,*res; // storing result of gai
    
    // common variables for recv/send msg()
    int numbytes;
    
    // variables for recv_msg() 
    struct sockaddr_storage their_addr; //sockaddr_storage = universal way of storing data supports sockaddr_in , sockaddr_in6 sockaddr_unix;
    socklen_t their_addr_len; // storing the length of addr
    char their_ip [INET6_ADDRSTRLEN]; //ip in presentable form

    // variables for send_msg()
    struct addrinfo dest_hints,*dest_struct;

    
   

 
    sockType socktype; // type of the socket




 
    

public:
    char buf[MAXBUFLEN]; // buffer for receving msgs;
    std::string sockName; // name of socket

    // helper function for getting readable ip 

        void *get_in_addr(struct sockaddr_storage *sa){
        if (sa->ss_family == AF_INET) {
            return &(((struct sockaddr_in*)sa)->sin_addr);
        }

        return &(((struct sockaddr_in6*)sa)->sin6_addr);
    }


    // poll functions

        static void init_ufds(std::vector<short>&flags){
            for(int i =0 ; i<FD_COUNT; i++){
                ufds[i].fd=fds[i];
                ufds[i].events=flags[i];

            }
        }


        static int init_poll(int timeout){
            return poll(ufds,fds.size(),timeout);
        }

    
    
    
    // init functions 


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
        
        this->fds_index=-1;  

        for(res=servinfo;res!=NULL;res=res->ai_next){

            if( (sockfd=socket(res->ai_family,res->ai_socktype,res->ai_protocol))==-1 ){
                std::string tmp = sockName+": socket";
                perror(tmp.c_str());
                continue;
            }

            int yes=1;

            if(socktype==MULTICAST)
                config_socket(SOL_SOCKET,SO_REUSEADDR,&yes,sizeof(yes));

            if( bind(sockfd,res->ai_addr, res->ai_addrlen)==-1){
                close(sockfd);
                std::string tmp = sockName+": bind";
                perror(tmp.c_str());
                continue;

            }
            fds.push_back(sockfd);
            this->fds_index=fds.size()-1;
            break;

        }
        if (res == NULL){
            std::cerr << sockName<< " : couldnt bind socket \n";
            return -1;
        }

        return 0;
     

    }
    


    // config functions

    void config_socket(int level , int opname, void* conf, int conf_size){
            int res = setsockopt(sockfd,level,opname,conf,conf_size);
            if(res == -1){
                perror("setsockopt failed");
            }
        }

    void config_sockName(std::string name){
        sockName=name;
    }
    
    void config_sockType(sockType type){
        socktype=type;
    }

    // sending_msg functions

    void create_dest_struct(std::string ip, std::string port_number){
            memset(&this->dest_hints,0,sizeof(dest_hints));
            getaddrinfo(ip.c_str(),port_number.c_str(),&dest_hints,&dest_struct);
    }

    int send_msg(std::string msg){
        numbytes= sendto(this->sockfd,msg.c_str(),msg.size()+1,0,this->dest_struct->ai_addr,this->dest_struct->ai_addrlen);
        return numbytes;
    }


    // receive_msg funcions

    void receive_msg(){
        their_addr_len = sizeof(their_addr);
        numbytes = recvfrom(sockfd,buf,MAXBUFLEN-1,0,(struct sockaddr*)&their_addr,&their_addr_len);
        buf[numbytes]='\0';
        inet_ntop(their_addr.ss_family, get_in_addr(&their_addr),their_ip , sizeof(their_ip) );

        std::cout<<"Bytes Recieved: "<<numbytes<<"\n";
        std::cout<<"Msg: "<<buf<<"\n";
        std::cout<<"Msg sender's IP: " << their_ip <<"\n\n\n\n";


    }

    

    BaseSocket(std::string sockName,sockType type,std::string topicName,int hint_family,int hint_socktype,int hint_flags,std::string gai_ip, std::string gai_port){
        init_hints(hint_family,hint_socktype,hint_flags);
        init_gai(gai_ip,gai_port);
        init_socket();
        
        this->sockName=sockName;
        this->socktype=type;
        this->topicName=topicName;

        std::cout<<"Initialision Successfull \n";
    }

    ~BaseSocket(){
        close(sockfd);
        freeaddrinfo(servinfo);
        freeaddrinfo(dest_struct);
    }

};
std::string BaseSocket::topicName;
std::vector<int> BaseSocket::fds;
std::vector<int> BaseSocket::pollin_happend(BaseSocket::FD_COUNT);
std::vector<int> BaseSocket::pollout_happend(BaseSocket::FD_COUNT);
struct  pollfd BaseSocket::ufds[BaseSocket::FD_COUNT];