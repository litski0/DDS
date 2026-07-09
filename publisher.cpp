#include "baseSocket.cpp"
#include "set"


class Publisher: public BaseSocket{

private: 
    int ttl;  // TimeToLive Mutlicast Message

public:
    std::set<std::pair<std::string,std::string>> subscription_list;
    
    Publisher(std::string sockName,sockType type,std::string topicName,int hint_family,int hint_socktype,int hint_flags,std::string gai_ip, std::string gai_port):BaseSocket(sockName,type,topicName,hint_family,hint_socktype,hint_flags,gai_ip,gai_port){

        // init
        ttl=1; 

        if(type==MULTICAST){
            config_socket(IPPROTO_IP,IP_MULTICAST_TTL,&ttl,sizeof(ttl)); 
        }



         

    }

};




int main (int argc, char* argv[]){
    
    // usage ./s.out or ./s.out <topic_name> <unicast_ip_addr> <unicast_port_number>  
    
    // default values;
    std::string UNICAST_IP_ADDR="192.168.1.14";
    std::string UNICAST_PORT_NUMBER="7411";
    std::string TOPIC_NAME= "Hello_World";

    if(argc==4){
        TOPIC_NAME=argv[1];
        UNICAST_IP_ADDR=argv[2];
        UNICAST_PORT_NUMBER=argv[3];
    }

    Publisher multicaster("PublisherM",sockType::MULTICAST,TOPIC_NAME,AF_UNSPEC,SOCK_DGRAM,AI_PASSIVE,MULTICAST_IP_ADDR,MULTICAST_PORT_NUMBER);
    Publisher unicaster("PublisherU",sockType::UNICAST,TOPIC_NAME,AF_UNSPEC,SOCK_DGRAM,AI_PASSIVE,UNICAST_IP_ADDR,UNICAST_PORT_NUMBER);
    
    std::vector<short>flags;
    for(int i=0;i<Publisher::FD_COUNT;i++){
        flags.push_back(POLLOUT|POLLIN);
    }

    Publisher::init_ufds(flags);


    auto start_time = now();
    auto end_time = start_time-Publisher::POLL_TIMEOUT;

    int num_event =-1;

    std::string sub_topic_name;
    std::string sub_ip_addr;
    std::string sub_port_number;

    int count =0;
    while(true){
        auto current_time=now();

        if(current_time>end_time){

            num_event = Publisher::init_poll(Publisher::POLL_TIMEOUT);
            end_time=now()+Publisher::POLL_TIMEOUT;
            
        
            if(num_event == -1){
                std::cout << "Poll Timeout\n" ;
            }
            else{

                for(int i=0;i<Publisher::FD_COUNT;i++){
                    Publisher::pollin_happend[i]=Publisher::ufds[i].revents & POLLIN;
                    Publisher::pollout_happend[i]=Publisher::ufds[i].revents & POLLOUT;
                    

                }

                for(int i =0 ; i<Publisher::FD_COUNT;i++){
                    
                    if(Publisher::pollin_happend[i]){
                            if(i==1){
                                std::cout<<"Unicaster got some message\n";
                                unicaster.receive_msg();

                                std::string msg(unicaster.buf);
                                int ind = msg.find("/");
                                sub_topic_name=msg.substr(0,ind);
                                std::string tmp = msg.substr(ind+1);
                                ind = tmp.find("/");
                                sub_ip_addr=tmp.substr(0,ind);
                                sub_port_number=tmp.substr(ind+1);
                               
                                if(sub_topic_name==TOPIC_NAME){
                                    unicaster.subscription_list.insert({sub_ip_addr,sub_port_number});
                                }
                        }
                    
                    }

                    if(Publisher::pollout_happend[i]){
                         if(i==0){
                            std::cout<<"Multicaster ready to send Message\n";
                            
                                                                            
                            multicaster.create_dest_struct(MULTICAST_IP_ADDR,MULTICAST_PORT_NUMBER);
                            int byteSend=multicaster.send_msg(TOPIC_NAME+"/"+UNICAST_IP_ADDR+"/"+UNICAST_PORT_NUMBER);
                            std::cout<<"Multcaster bytes Send:"<<byteSend<<"\n";

                        }

                        if(i==1){
                            for(auto ele : unicaster.subscription_list){
                                unicaster.create_dest_struct(ele.first,ele.second);
                                int byteSend=unicaster.send_msg("Hello World: "+std::to_string(count));
                                std::cout<<"Unicaster bytes Send: "<<byteSend<<"\n";
                            }
                            count++;

                        }

                    }
                
                }


            
            }
        
        
        
        
        
        
        }



    }

    
    


}

