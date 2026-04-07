#include <stdio.h>
#include <cgicc/HTTPHTMLHeader.h>
#include <cgicc/Cgicc.h>
int main(){
    
    std::cout << cgicc::HTTPHTMLHeader() << std::endl;
    std::cout << "hello world" << std::endl;
    
    
    cgicc::Cgicc cgicc;
    for (const auto& value: cgicc.getElements()) {
        std::cout << value.getName() << "=" << value.getValue() << "<br/>" << std::endl;
    }
    return 0;

}
