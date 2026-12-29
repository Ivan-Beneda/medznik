#include "Expedition.h"

namespace basin
{
namespace
{
struct Orbit
{
    Point at,velocity;
    double arc;
};
Orbit path(double t,int index)
{
    // Intrinsic speed eases to a grazing pause. Short steps, not uniform
    // sliding, are driven by distance along the ellipsoidal ground path.
    const double cycle=t*.69+index*2.08;
    const double base=index?.178:.212;
    const double a=base*(t-std::sin(cycle)/.69)+index*.84;
    const double x=std::cos(a),y=std::sin(a);
    const double approximateArc=1.454*a-.141*std::sin(2*a)-.0034*std::sin(4*a);
    return {pastures[std::size_t(index)]+Point{1.72*x,1.16*y},
            Point{-1.72*y,1.16*x}*(base*(1.-std::cos(cycle))+.041),approximateArc};
}
}

void Expedition::wildlife(double dt)
{
    for (int i=0;i<2;++i)
    {
        const auto k=std::size_t(i);
        const auto motion=path(field.seconds,i);
        const auto relative=motion.at+avoidance[k]-field.at;
        const double range=relative.length();
        // Keep the encounter non-violent. Coming too close sends the animal
        // away from the boot noise; it gradually returns after the observer leaves.
        Point wanted{};
        if (range<5.4)
        {
            const auto flight=range>.08 ? relative.unit() : motion.velocity.unit();
            wanted=flight*(1.-smooth(2.45,5.4,range))*3.33;
            const auto inward=(motion.at-pastures[k])+avoidance[k];
            const double diversion=smooth(2.4,4.14,inward.length());
            wanted=wanted-inward.unit()*(3.92*diversion);
            if (range<2.77) wanted=wanted+flight.right()*2.58;
        }
        else wanted=avoidance[k]*-.68;
        urge[k]=urge[k]+(wanted-urge[k])*std::min(1.,dt*7.9);
        const Point before=avoidance[k];
        avoidance[k]=before+urge[k]*dt;
        const auto r=motion.at-pastures[k]+avoidance[k];
        if (r.sq()>4.18*4.18) avoidance[k]=pastures[k]+r.unit()*4.18-motion.at;
        extraStride[k]+=(avoidance[k]-before).length()*.73;
    }
}

Animal Expedition::animal(int index) const
{
    const auto k=std::size_t(index);
    const auto t=field.seconds;
    const auto motion=path(t,index);
    const auto p=motion.at+avoidance[k];
    const auto v=(motion.velocity+urge[k]).unit();
    const double size=index?.89:1.04;
    const double stride=(motion.arc+extraStride[k])/(.462*size)*Circle+index*.8;
    const double grade=land.z(p+v*.407)-land.z(p-v*.407);
    const double pitch=clamp(std::atan2(grade,.814)/Degree,-24.,24.);
    const auto eye=field.at-p;
    const double alert=1.-smooth(4.7,10.,eye.length());
    const double speed=(motion.velocity+urge[k]).length();
    const double forage=(1-alert)*(1.-smooth(.051,.28,speed));
    const double glance=clamp(delta(eye.bearing(),v.bearing()),-39.,39.)*alert;
    return {p,land.z(p),v.bearing(),stride,size,pitch,
            -68.*forage+4.*std::sin(t*1.41)+alert*6.,
            glance+8.*std::sin(t*.923+index),.008*std::sin(stride*2)};
}

Limb Expedition::stance(const Animal& goat,int leg) const
{
    const bool fore=leg<2;
    const double side=(leg%2) ? 1. : -1.;
    const double k=goat.size;
    const auto axis=direction(goat.bearing);
    const Point lateral=axis.right()*(side*(fore?.079:.087)*k);
    const double angle=goat.pitch*Degree;
    const double x0=fore?.314:-.317;
    const double z0=fore?.64:.671;
    const double rotation=x0*std::sin(angle)+(z0-.642)*std::cos(angle);
    const double top=.642+rotation;
    const double origin=goat.elevation+goat.bounce;
    Point hip{x0*std::cos(angle)-(z0-.642)*std::sin(angle),top};
    const double p=goat.pace/Circle+(side>0?.5:0.)+(fore?.0:.316);
    const double cycle=p-std::floor(p),swing=saturate((cycle-.62)/.38);
    const double run=cycle<.62 ? .14322-.462*cycle : -.14322+.28644*smooth(0.,1.,swing);
    const double h=cycle<.62 ? 0. : .083*std::sin(swing*Circle*.5);
    const double reach=x0+(fore?.012:-.014)+run;
    const double foot=land.z(goat.at+lateral+axis*(reach*k));
    const Point ankle{reach,(foot-origin)/k+.071+h};
    const double bent=(fore?.034:-.041)-run*.32;
    const Point hock=ankle+Point{bent,std::sqrt(.197*.197-bent*bent)};
    const Point deltaTo=hock-hip;
    const double distance=std::max(.01,deltaTo.length());
    const double upper=fore?.213:.241,lower=fore?.218:.258;
    const double along=clamp((distance*distance+upper*upper-lower*lower)/(2*distance),0.,distance);
    const double normal=std::sqrt(std::max(.000001,upper*upper-along*along))*(fore?-1.:1.);
    const Point knee=hip+deltaTo.unit()*along+deltaTo.unit().right()*normal;
    const Point joints[]={hip,knee,hock,ankle};
    Limb result{};
    for (std::size_t j=0;j<4;++j)
    {
        result.at[j]=goat.at+lateral+axis*(joints[j].x*k);
        result.height[j]=origin+joints[j].y*k;
    }
    return result;
}
}
