#include "Suspension.h"
#include <algorithm>
#include <cassert>
#include <iostream>

using namespace basin;
using Sample=Suspension;

int main()
{
    int completed=0,frames=0;
    for (double rate:{10.,24.,30.,47.5,60.,75.,99.,120.,144.,165.,240.})
    for (bool winter:{false,true})
    for (bool assisted:{false,true})
    for (int mask=0;mask<=7;++mask)
    {
        const double dt=1./rate;
        int progress=mask;
        Sample model;
        model.begin(winter,mask,assisted);
        auto tick=[&]()
        {
            model.advance(dt,progress);
            for (int k=0;k<3;++k)
            {
                auto cylinder=model.glass(k);
                assert(cylinder.volume>=0 && cylinder.volume<=1.);
                assert(cylinder.settled>=0 && cylinder.settled<=1.);
                const auto total=model.depth(k)+model.haze(k)*cylinder.volume;
                assert(std::abs(total-model.weight(k)*cylinder.volume)<1.e-12);
            }
            ++frames;
        };
        for (int k=0;k<3;++k)
        {
            if (progress&(1<<k)) continue;
            for (int i=0;i<4 && model.tap!=k;++i) model.move(1);
            assert(model.tap==k);
            assert(model.pour()==Sample::Feedback::Start);
            model.move(1);
            assert(model.tap==k);
            for (int n=0;n<rate;++n) tick();
            assert(model.pour()==Sample::Feedback::Under);
            if (!assisted)
            {
                assert(model.pour()==Sample::Feedback::Start);
                for (int n=0;n<rate*8;++n) tick();
                assert(model.glass(k).volume==0.);
                assert(!(progress&(1<<k)));
            }
            assert(model.pour()==Sample::Feedback::Start);
            for (int n=0;n<rate*6 && model.glass(k).volume<.75;++n) tick();
            if (!assisted) assert(model.pour()==Sample::Feedback::Closed);
            for (int n=0;n<rate*3;++n) tick();
            assert(model.glass(k).mode==Sample::Mode::Ready);
            assert(progress&(1<<k));
            assert(model.pour()==Sample::Feedback::Locked);
        }
        assert(model.ready() && progress==7);
        const double stream=model.depth(1),near=model.depth(model.lower()),far=model.depth(model.upper());
        assert(near>far*7 && stream>far*6 && std::abs(stream-near)<std::abs(stream-far));
        for (int n=0;n<24;++n)
        {
            assert(model.tap!=1);
            model.move(n%2?1:-1);
        }
        ++completed;
    }
    std::cout << "Sediment " << completed << " comparisons, " << frames
              << " frames. All eight save combinations, both seasons, assisted and manual, 10 to 240 Hz.\n";
}
