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



#define UNICAST_PORT_NUMBER "7411"
#define UNICAST_IP_ADDR "192.168.1.14"


#define FD_COUNT 2  // number of file descriptor

#define POLL_TIMEOUT 2  // every 2s referesh poll

#define MAXBUFLEN 30

#define STATE_UNICAST_SEND 1
#define TOPIC_NAME "hello_world"


auto now = []() {
        auto duration = std::chrono::steady_clock::now().time_since_epoch();
        return std::chrono::duration<double>(duration).count();
    };



class Sender{
public:
    u_char ttl;
    int sockfd;
    int fds_index;

    static struct  pollfd ufds[FD_COUNT];
    static std::vector<int>fds;
    static std::vector<int> pollin_happend;
    static std::vector<int> pollout_happend;
    int numbytes;


    struct addrinfo *servinfo,*p;
    char buf [MAXBUFLEN];
    char s [INET6_ADDRSTRLEN];
    struct addrinfo dest_hints,*dest_struct;



private:
    int status;
 
    struct addrinfo hints;


    struct ip_mreq mreq;
    struct sockaddr_storage their_addr; //sockaddr_storage = universal way of storing data supports sockaddr_in , sockaddr_in6 sockaddr_unix;
    socklen_t their_addr_len;


  

public:


    void *get_in_addr(struct sockaddr_storage *sa){
        if (sa->ss_family == AF_INET) {
            return &(((struct sockaddr_in*)sa)->sin_addr);
        }

        return &(((struct sockaddr_in6*)sa)->sin6_addr);
    }

    static void init_ufds(std::vector<short>&flags){
        for(int i =0 ; i<FD_COUNT; i++){
            ufds[i].fd=fds[i];
            ufds[i].events=flags[i];

        }
    }

    static int init_poll(int timeout){
        return poll(ufds,fds.size(),timeout);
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
        
        this->fds_index=-1;  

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
            Sender::fds.push_back(sockfd);
            this->fds_index=fds.size()-1;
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

    void configure_socket_multicast_add(){
        mreq.imr_multiaddr = ((struct sockaddr_in*)p->ai_addr)->sin_addr;  
        mreq.imr_interface.s_addr= htonl(INADDR_ANY);
        configure_socket(IPPROTO_IP,IP_ADD_MEMBERSHIP,&this->mreq,sizeof(this->mreq));
        
    }


    int send_msg(std::string msg){
        numbytes= sendto(this->sockfd,msg.c_str(),msg.size()+1,0,this->dest_struct->ai_addr,this->dest_struct->ai_addrlen);
        return numbytes;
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

    void create_dest_struct(std::string ip, std::string port_number){
        memset(&this->dest_hints,0,sizeof(dest_hints));
        getaddrinfo(ip.c_str(),port_number.c_str(),&dest_hints,&dest_struct);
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
        if(fds_index!=-1)
        fds.erase(fds.begin()+ this->fds_index);
       
    }

};


std::vector<int> Sender::fds;
std::vector<int> Sender::pollin_happend(2);
std::vector<int> Sender::pollout_happend(2);
struct  pollfd Sender::ufds[FD_COUNT];


int main (void){
    int state= 0;
    Sender multicaster(AF_UNSPEC,SOCK_DGRAM,AI_PASSIVE,MULTICAST_IP_ADDR,MULTICAST_PORT_NUMBER);
                    // multicaster.send_msg("Hello World");
                // std::cout<<"Sent a msg \n";
                // end_time=now()+2;
    multicaster.ttl=1;

    multicaster.configure_socket(IPPROTO_IP,IP_MULTICAST_TTL,&multicaster.ttl,sizeof(multicaster.ttl));
    multicaster.configure_socket_multicast_add();

    Sender unicaster(AF_UNSPEC,SOCK_DGRAM,AI_PASSIVE,UNICAST_IP_ADDR,UNICAST_PORT_NUMBER);

    std::vector<short>flags;
    for(int i=0;i<FD_COUNT;i++){
        flags.push_back(POLLOUT|POLLIN);
    }
    
    Sender::init_ufds(flags);
    

   

    auto start_time = now();
    auto end_time = start_time-POLL_TIMEOUT;

    int num_event =-1;

    std::string topic_name;
    std::string ip_number;
    std::string port_number;

    
    while(true){
      
           
            
            
            auto current_time=now();

            if(current_time>end_time){
                // multicaster.send_msg("Hello World");
                // std::cout<<"Sent a msg \n";
                // end_time=now()+2;
                num_event = Sender::init_poll(POLL_TIMEOUT);
                end_time=now()+POLL_TIMEOUT;
           
            
            

            if(num_event == -1){
                std::cout << "Poll Timeout\n" ;
            }else{
               
                for(int i=0;i<FD_COUNT;i++){
                    Sender::pollin_happend[i]=Sender::ufds[i].revents & POLLIN;
                    Sender::pollout_happend[i]=Sender::ufds[i].revents & POLLOUT;
                    

                }

                for(int i=0;i<FD_COUNT;i++){
                    std::cout<<"pollin_happend["<<i<<"]: "<<Sender::pollin_happend[i]<<"\n";
                    std::cout<<"pollout_happend["<<i<<"]: "<<Sender::pollout_happend[i]<<"\n";

                }


                for(int i =0 ; i<FD_COUNT;i++){
                    if(Sender::pollin_happend[i]){
                        // if(i==0){
                        //     // std::cout<<"MultiCaster got some message\n";
                        //     // multicaster.receive_msg();
                        //     continue;

                           
                            

                        // }
                        if(i==1){
                            std::cout<<"Unicaster got some message\n";
                            unicaster.receive_msg();

                            std::string unicast_msg(unicaster.buf);
                            int ind = unicast_msg.find("/");
                            topic_name= unicast_msg.substr(0,ind);
                            std::string ip_port_number = unicast_msg.substr(ind+1);
                            ind = ip_port_number.find("/");
                            ip_number=ip_port_number.substr(0,ind);
                            port_number=ip_port_number.substr(ind+1);
                            state=STATE_UNICAST_SEND;

                        }
                    }

                    if(Sender::pollout_happend[i]){
                        if(i==0){
                            std::cout<<"Multicaster ready to send Message\n";
                            

                            multicaster.create_dest_struct(MULTICAST_IP_ADDR,MULTICAST_PORT_NUMBER);
                            multicaster.send_msg(TOPIC_NAME "/" UNICAST_IP_ADDR "/" UNICAST_PORT_NUMBER);
                            std::cout<<"Multcaster bytes Send:"<<multicaster.numbytes<<"\n";

                        }
                        if (i==1)
                        {
                            if(state==STATE_UNICAST_SEND){
                                unicaster.create_dest_struct(ip_number,port_number);
                                unicaster.send_msg("Hello World");
                                std::cout<<"Unicaster bytes Send : "<< unicaster.numbytes<<"\n";
                            }
                        }
                        
                    }
                }
            }
        }

        
        
    }
}



