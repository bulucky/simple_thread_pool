#include "producer_customer.hpp"

int main(int argc, char const *argv[])
{   
    std::cout << "-----producer customer-----" << std::endl;

    producerCustomerModel<int> pcm(true, 30, 2, 2);

    while(true) {

    }
    return 0;
}