#include "diagnostic_informer.h"

#include <string>

int main() {
    setup_diagnostic_informer();

    auto& informer = diagnostic_informer::instance();
    informer.commit(std::string("test"));

    return 0;
}
