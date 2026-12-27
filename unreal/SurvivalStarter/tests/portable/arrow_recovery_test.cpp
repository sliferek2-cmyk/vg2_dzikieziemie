#include "SurvivalArrowRecovery.h"
#include <cassert>
int main(){
    using namespace DzRecovery;
    int calls=0;
    Batch body;
    auto first=body.collect(100,[&](){return calls++;},[](int n){assert(n==70);return 0;});
    assert(first.broken==30 && first.saved==0);
    auto next=body.collect(70,[&](){return calls++;},[](int n){assert(n==70);return 3;});
    assert(next.broken==0 && next.saved==3 && calls==100);
    auto rest=body.collect(67,[&](){return calls++;},[](int n){return n;});
    assert(rest.saved==67 && rest.broken==0 && calls==100);
    auto empty=body.collect(0,[]{return 0;},[](int){assert(false);return 0;});
    assert(empty.saved==0 && empty.broken==0);
    Batch other;
    auto broken=other.collect(1,[]{return 29;},[](int){assert(false);return 0;});
    assert(broken.broken==1 && broken.saved==0);
    Batch fatal;
    assert(fatal.collect(1,[]{return 30;},[](int n){return n;}).saved==1);
}
