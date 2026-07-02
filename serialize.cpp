#include <bits/stdc++.h>


// do i need classes and objects ? ?


// basic function should do right ?? 

// template or non template ?? 
// creatign a basic fucntion which i can think of right now woud improve later on


// TODO: need to properly implement the standard of CDR 
// 1. Little vs Big Endian
// 2.  compact surfaces

using Buffer = std::vector<uint8_t>;

//  OOPs 

class CDRMessage{

public: 
    Buffer buffer;
    size_t read_cursor=0;

    void debug(){
        for(auto i: this->buffer){
            std::cout << std::hex << static_cast<int>(i)<<"\t";
        }
        std::cout<<"\n";
    }

    template <typename T>
    void write_align(T x){
        int n = sizeof(T);
        int buf_size=this->buffer.size();
        while(buf_size%n!=0){
            this->buffer.push_back(0);
            buf_size=this->buffer.size();
        }
    }


    template <typename T>
    void read_align(T x){
        int n = sizeof(T);
        while(this->read_cursor%n!=0){
            this->read_cursor++;
        }

    }

    void serialize(uint8_t x){
        this->buffer.push_back(x);
    }



    void serialize(uint32_t x){
        write_align(x);

        // need to push one byte at a time 
        // hopefully giving little / big endian (>>8 / >>(sizeof(x)-i-1)*8)

        // Approach v1 :
        //  0xAABBCCDD 
        //  0xAABBCCDD & 0xFF = the last byte
        // 0xAABBCCDD & 0xFF00 >> 8 = second last byte
        // 0xAABBCCDD & 0xFF0000 >> 16 = third last byte
        //  0xAABBCCDD & 0xFF000000 >> 24 = third last byte
        //  and then push all the result

        // Approach v2: 
        // 0xAABBCCDD >> 0 & 0xFF  
        // 0xAABBCCDD >> 8  & 0xFF  
        // 0xAABBCCDD >> 16  & 0xFF
        // 0xAABBCCDD >> 24  & 0xFF  



        for(int i=0;i<sizeof(x);i++){
            uint8_t tmp = (x  >> (8*(sizeof(x)-i-1))) & 0xFF ;
            this->buffer.push_back(tmp);
        }

    }


    void serialize (std::string_view x){
        // implementing 9.3.2.7 of the CORBA specs by OMG

        uint32_t len = x.length()+1; // +1 for null terminator
        serialize(len);  // len is 4 bytes , therefore can be serialized using uint32_t
        for(auto i: x){
            serialize(static_cast<uint8_t>(i));
        }
        buffer.push_back(0x00); // adding null terminator


    }



    uint8_t deserialize_uint8_t(void){
       return this->buffer[this->read_cursor++];
    }




    uint32_t deserialize_uint32_t(void){
        uint32_t tmp =0; 
        read_align(tmp);
        for(int i=0;i<sizeof(uint32_t);i++){
            tmp<<=8; 
            tmp+=static_cast<uint32_t>(buffer[read_cursor++]);
            

        }
        return tmp;
    }



    std::string deserialize_string(void){
        std::string tmp;
        uint32_t len = deserialize_uint32_t();
        for(uint32_t i =0 ; i <len-1 ; i++){
            tmp += this->buffer[this->read_cursor++];
        }
        read_cursor++; //skipping null terminator
        return tmp;
    }       


};



int main (void){

    CDRMessage message;
    message.serialize("H");
    message.serialize(0xAABBCCDD);
    message.serialize("Hello");

    message.debug();

    std::cout<<message.deserialize_string()<< "\n";
    std::cout<< message.deserialize_uint32_t()<< "\n";
    std::cout<<message.deserialize_string()<< "\n";
   


    return 0;
}

