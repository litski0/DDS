#include "baseSocket.cpp"

class Subscriber: public BaseSocket{

private:
   struct ip_mreq mreq;

public: 
    Subscriber(std::string sockName,sockType type,std::string topicName,int hint_family,int hint_socktype,int hint_flags,std::string gai_ip, std::string gai_port):BaseSocket(sockName,type,topicName,hint_family,hint_socktype,hint_flags,gai_ip,gai_port){

        // init
         

        if(type==MULTICAST){
            mreq.imr_multiaddr = ((struct sockaddr_in*)res->ai_addr)->sin_addr;  
            mreq.imr_interface.s_addr= htonl(INADDR_ANY);
            config_socket(IPPROTO_IP,IP_ADD_MEMBERSHIP,&this->mreq,sizeof(this->mreq));
            
        }      

    }

};



int main (int argc, char* argv[]){
    
    // usage ./s.out or ./s.out <topic_name> <unicast_ip_addr> <unicast_port_number>  
    
    // default values;
    std::string UNICAST_IP_ADDR="192.168.1.14";
    std::string UNICAST_PORT_NUMBER="7412";
    std::string TOPIC_NAME= "Hello_World";

    if(argc==4){
        TOPIC_NAME=argv[1];
        UNICAST_IP_ADDR=argv[2];
        UNICAST_PORT_NUMBER=argv[3];
    }

    Subscriber multicaster("SubscriberM",sockType::MULTICAST,TOPIC_NAME,AF_UNSPEC,SOCK_DGRAM,AI_PASSIVE,MULTICAST_IP_ADDR,MULTICAST_PORT_NUMBER);
    Subscriber unicaster("SubscriberU",sockType::UNICAST,TOPIC_NAME,AF_UNSPEC,SOCK_DGRAM,AI_PASSIVE,UNICAST_IP_ADDR,UNICAST_PORT_NUMBER);
    
    std::vector<short>flags;
    for(int i=0;i<Subscriber::FD_COUNT;i++){
        flags.push_back(POLLOUT|POLLIN);
    }

    Subscriber::init_ufds(flags);


    auto start_time = now();
    auto end_time = start_time-Subscriber::POLL_TIMEOUT;

    int num_event =-1;

    std::string pub_topic_name;
    std::string pub_ip_addr;
    std::string pub_port_number;

   
    while(true){
        auto current_time=now();

        if(current_time>end_time){

            num_event = Subscriber::init_poll(Subscriber::POLL_TIMEOUT);
            end_time=now()+Subscriber::POLL_TIMEOUT;
            
        
            if(num_event == -1){
                std::cout << "Poll Timeout\n" ;
            }
            else{

                for(int i=0;i<Subscriber::FD_COUNT;i++){
                    Subscriber::pollin_happend[i]=Subscriber::ufds[i].revents & POLLIN;
                    Subscriber::pollout_happend[i]=Subscriber::ufds[i].revents & POLLOUT;
                    

                }

                for(int i =0 ; i<Subscriber::FD_COUNT;i++){
                    
                    if(Subscriber::pollin_happend[i]){
                            if(i==0 && !Subscriber::pollin_happend[1]){
                                std::cout<<multicaster.sockName<<" got some message\n";
                                multicaster.receive_msg();

                                std::string msg(multicaster.buf);
                                int ind = msg.find("/");
                                pub_topic_name=msg.substr(0,ind);
                                std::string tmp = msg.substr(ind+1);
                                ind = tmp.find("/");
                                pub_ip_addr=tmp.substr(0,ind);
                                pub_port_number=tmp.substr(ind+1);
                               
                               
                        }
                        if(i==1){
                            unicaster.receive_msg();
                            continue;
                        }
                    
                    }

                    if(Subscriber::pollout_happend[i]){
                        if(i==1 and TOPIC_NAME==pub_topic_name){
                           unicaster.create_dest_struct(pub_ip_addr,pub_port_number);
                           unicaster.send_msg(TOPIC_NAME+"/"+UNICAST_IP_ADDR+"/"+UNICAST_PORT_NUMBER);
                        }

                    }
                
                }
            
            }
        }

    }
}



