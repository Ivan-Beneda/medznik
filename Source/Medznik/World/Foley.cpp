#include "Listening.h"

namespace basin
{
namespace
{
// Original non-musical Foley. Analytic resonators provide metal, wood and
// glass. A pair of noisy bands provides friction, paper and short scuffs.
struct Impression
{
    std::vector<float> pcm;
    Random rng;
    static constexpr int Hz=FieldSound::Rate;
    double vary(double scale=1.) { return rng.range(1.-scale*.065,1.+scale*.065); }
    int begin(double at,double duration)
    {
        const auto first=std::size_t(at*Hz);
        const auto end=std::size_t(duration*Hz)+first+4;
        if (pcm.size()<end) pcm.resize(end,0.f);
        return static_cast<int>(first);
    }
    void mode(double at,double frequency,double decay,double amount,double attack=.0013)
    {
        const double seconds=std::min(1.63,decay*7.7);
        const double pitch=frequency*vary(.58);
        const double rate=std::exp(-1./(Hz*decay));
        const double a=2*std::cos(Circle*pitch/Hz)*rate,b=-rate*rate;
        double previous=0,current=std::sin(Circle*pitch/Hz);
        const int offset=begin(at,seconds);
        const int n=int(seconds*Hz);
        for (int i=0;i<n;++i)
        {
            const double level=std::min(1.,i/(Hz*attack))*std::min(1.,(n-i)/72.);
            pcm[std::size_t(offset+i)]+=float(current*amount*level);
            const double next=current*a+previous*b;
            previous=current;
            current=next;
        }
    }
    void scrape(double at,double length,double low,double high,double peak,double up=.09)
    {
        const int offset=begin(at,length),n=int(length*Hz);
        const double a=1.-std::exp(-Circle*low/Hz),b=1.-std::exp(-Circle*high/Hz);
        double slow=0,quick=0;
        for (int i=0;i<n;++i)
        {
            const double x=double(i)/n,s=rng.range(-1.,1.);
            slow+=a*(s-slow);
            quick+=b*(s-quick);
            const double env=smooth(0.,up,x)*(1.-smooth(up,1.,x));
            pcm[std::size_t(offset+i)]+=float(peak*env*(quick-slow));
        }
    }
    void glance(double at,double length,double from,double to,double peak,double jitter=0)
    {
        int base=begin(at,length),n=int(length*Hz);
        double phase=0,breath=0;
        for (int i=0;i<n;++i)
        {
            const double x=double(i)/n;
            const double env=smooth(0.,.21,x)*(1.-smooth(.23,1.,x));
            breath=.979*breath+.021*rng.range(-jitter,jitter);
            phase+=Circle*(from+(to-from)*x+breath)/Hz;
            pcm[std::size_t(base+i)]+=float(peak*env*(std::sin(phase)+.17*std::sin(2.07*phase)));
        }
    }
    void mechanism(double at,double scale,double strength)
    {
        scrape(at,.032,430,6850,.34*strength);
        for (double hz:{343.,1140.,1958.,4052.})
            mode(at,hz*scale,.023*vary(),.08*strength);
        mode(at+.003,122*scale,.017,.19*strength);
    }
    void impact(double at,double f,double strength)
    {
        mode(at,f,.021,.34*strength,.0035);
        mode(at,f*1.89,.016,.17*strength,.0042);
        scrape(at,.064,71,850,.55*strength);
    }
    void grit(double at,double width,double strength,int count)
    {
        for (int i=0;i<count;++i)
        {
            const double t=at+rng.range(0,width);
            scrape(t,rng.range(.005,.017),562,rng.range(1700,6900),strength*rng.range(.26,1.08));
        }
    }
    void foot(Effect key)
    {
        const bool dirt=key==Effect::FootEarth;
        const bool deck=key==Effect::FootBoard;
        const double lag=rng.range(.057,.118);
        scrape(0,.125,79,723,.39,.39);
        mode(.019,deck?73:dirt?67:82,.032,.17,.011);
        mode(lag+.009,deck?91:72,.021,.142,.019);
        scrape(.013,.113,56,410,.49,.25);
        if (deck)
        {
            for (double f:{141.,372.,847.,1442.}) mode(.022,f,.047,.097);
            glance(lag,.132,473,333,.032,92.);
            scrape(.029,.181,140,1296,.25);
        }
        else if (dirt)
        {
            grit(.025,.109,.066,49);
            grit(lag+.043,.074,.054,29);
            scrape(.021,.189,81,1703,.18,.31);
        }
        else
        {
            grit(.021,.072,.103,13);
            grit(lag,.127,.106,11);
            scrape(.014,.119,84,3347,.145);
            mode(lag+.042,609,.016,.044);
        }
        scrape(lag+.032,.158,141,2380,.083,.32);
    }
    void bell(double at,double weight)
    {
        for (double hz:{835.,1738.,2811.,4784.})
            mode(at,hz,.158,weight*.131);
        mechanism(at,.85,.39*weight);
    }
    void glass(double at,double weight)
    {
        mode(at,1468.,.138,.19*weight);
        mode(at,3747.,.067,.073*weight);
        mode(at,4028.,.051,.045*weight);
        scrape(at,.032,482,5512,.184*weight);
    }
    void sound(Effect fx)
    {
        switch (fx)
        {
        case Effect::Paper: case Effect::Fold:
        {
            const bool page=fx==Effect::Fold;
            const double length=page?.31:.21;
            scrape(0,length,300,5147,.19,.32);
            scrape(length*.38,length*.71,144,2321,.26,.38);
            grit(.046,length*.42,.068,43);
            scrape(length*.81,.027,80,4668,.25);
            impact(length*.82,136.,.15);
            break;
        }
        case Effect::Pencil:
        {
            double at=0;
            for (int i=0;i<5;++i)
            {
                const double speed=rng.range(.032,.068);
                scrape(at,speed,670,5450,.203,.34);
                scrape(at,speed,1800,6800,.079,.13);
                mode(at,687,.012,.043);
                at+=speed+rng.range(.001,.022);
            }
            break;
        }
        case Effect::Tick:mechanism(0,1.31,.24);break;
        case Effect::Lock:
            mechanism(0,.71,1.);
            scrape(.015,.138,166,1531,.24,.31);
            impact(.119,151,.91);
            mechanism(.132,.73,.77);
            break;
        case Effect::Snap:
            mechanism(0,1.53,.81);
            scrape(.01,.058,544,2461,.22);
            mechanism(.061,1.18,.69);
            break;
        case Effect::Turn:
            scrape(0,.086,211,2880,.2,.11);
            mechanism(.009,.98,.44);
            mechanism(.058,1.2,.27);
            break;
        case Effect::Ring:
            for (int i=0;i<5;++i) bell(.058*i,i%2?.53:.79);
            break;
        case Effect::Drawer:case Effect::Door:
        {
            const bool large=fx==Effect::Door;
            const double d=large?.69:.29;
            impact(0,85,.84);
            for (int tick=0;tick<(large?16:6);++tick)
            {
                const double time=tick*.03+rng.range(0.,.019);
                const double freq=(large?179:325)*vary(3.);
                mode(.052+time,freq,.013,.043);
                mode(.073+time,freq*2.39,.012,.017);
            }
            scrape(.021,d,57,940,.51,.36);
            scrape(.052,d*.77,323,2597,.16,.54);
            grit(.134,d*.73,.085,21);
            impact(d,101,.83);
            mechanism(d+.009,.44,.67);
            break;
        }
        case Effect::Take:
            scrape(0,.28,240,2446,.23,.31);
            mechanism(.103,.64,.59);
            mechanism(.251,1.05,.33);
            break;
        case Effect::Tap:impact(0,227,.38);break;
        case Effect::FootStone:case Effect::FootEarth:case Effect::FootBoard:
            foot(fx);
            break;
        case Effect::Gear:
            mechanism(.0,.54,.56);
            scrape(.02,.102,132,1473,.18);
            break;
        case Effect::Stove:
            impact(0,123,.76);
            scrape(.05,.71,142,1511,.27,.15);
            grit(.084,.48,.167,33);
            break;
        case Effect::Motor:
            mechanism(0,.68,.71);
            impact(.12,69,.92);
            glance(.124,1.28,24,101,.161,9.);
            scrape(.1,1.4,48,1037,.46,.39);
            for (int i=0;i<9;++i) mechanism(.136+i*.166-.007*i*i,.31,.33);
            break;
        case Effect::Relay:
            mechanism(.0,.87,.68);
            impact(.041,166,.31);
            mechanism(.071,.82,.39);
            break;
        case Effect::Wind:scrape(0,1.18,61,1037,.22,.33);break;
        case Effect::Bird:
            glance(.0,.087,2534,3950,.107,247.);
            glance(.111,.145,3860,2431,.132,315.);
            scrape(.031,.28,2257,7171,.025,.41);
            break;
        case Effect::Chamois:
            scrape(0,.39,1210,4870,.18,.27);
            glance(.036,.235,1327,2211,.22,249.);
            scrape(.26,.26,1042,3081,.126,.23);
            break;
        case Effect::Success:
            // A spring-loaded field stamp, with a clacking brass return.
            impact(.0,119,.89);
            mechanism(.0,.77,.94);
            mechanism(.073,.58,.47);
            mode(.078,2688,.14,.069);
            scrape(.085,.18,220,2638,.07);
            break;
        case Effect::Pour:
            mechanism(.0,1.14,.47);
            scrape(.01,.229,440,3390,.2,.41);
            for (int i=0;i<6;++i)
            {
                const double f=rng.range(810,1930.);
                glance(.042+i*.026,.057,f,f*1.48,.052,84.);
            }
            break;
        case Effect::Glass:glass(.0,.71);glass(.049,.34);break;
        case Effect::Drain:
            impact(0,119,.46);
            scrape(.02,.82,80,1297,.433,.12);
            for (int i=0;i<11;++i)
            {
                const double f=rng.range(135,373.);
                glance(i*.079,.093,f,f*1.84,.113,36.);
            }
            break;
        }
    }
};
}

void FieldSound::design()
{
    for (int i=0;i<EffectCount;++i)
    {
        for (int variant=0;variant<Variations;++variant)
        {
            Impression item{{},Random{std::uint32_t(97812+i*271+variant*83)}};
            item.sound(Effect(i));
            bank[std::size_t(i)][std::size_t(variant)]=std::move(item.pcm);
        }
    }
    // Continuous cage, traction motor, water jet and field-line static.
    // Frequencies are integer cycle counts over the window. A short
    // equal-power splice closes the independent filtered noise bed.
    for (int k=0;k<4;++k)
    {
        Random noise{std::uint32_t(36174+k*311)};
        auto& dst=loops[std::size_t(4+k)];
        constexpr int length=Rate*3,overlap=Rate/4;
        dst.resize(std::size_t(length)*2);
        std::vector<float> mono(length+overlap);
        double low=0,high=0;
        for (int i=0;i<length+overlap;++i)
        {
            double a=Circle*i/length;
            const auto v=noise.range(-1,1);
            low+=(k<2?.025:.25)*(v-low);
            high+=(k<2?.17:.78)*(v-high);
            const double pulse=.68+.25*std::sin(9*a)+.07*std::sin(43*a);
            double result=(high-low)*pulse;
            if (k==0)
            {
                const double rattle=std::pow(.5+.5*std::sin(22*a),13.);
                result=result*(.36+.38*rattle)+.038*std::sin(189*a)+.016*std::sin(731*a+2*std::sin(4*a));
            }
            else if (k==1)
            {
                result=result*.27+.056*std::sin(144*a)+.017*std::sin(293*a+.66*std::sin(8*a))
                    +.006*std::sin(1181*a);
            }
            else if (k==2) result=result*.191+.023*std::sin(3011*a+16*std::sin(140*a));
            else result=result*.077;
            mono[std::size_t(i)]=float(result);
        }
        for (int i=0;i<length;++i)
        {
            const auto j=std::size_t(i);
            float value=mono[j];
            if (i<overlap)
            {
                const double arc=Circle*.25*i/overlap;
                value=float(std::sin(arc)*value+std::cos(arc)*mono[j+length]);
            }
            dst[j*2]=convert(value);
        }
        for (int i=0;i<length;++i)
        {
            const auto n=std::size_t(i)*2;
            dst[n+1]=convert((.69f*dst[n]+.31f*dst[std::size_t((i+length-11)%length)*2])/32768.f);
        }
    }
}
}
