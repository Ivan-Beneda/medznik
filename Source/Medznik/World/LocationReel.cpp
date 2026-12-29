#include "Rehearsal.h"

namespace basin
{
// An editable shot list for a live input rehearsal. No scene changes,
// camera cuts or replay-state loading inside a take. The recorder can only
// start and stop writing the normal rendered frame and its game sound.
void Rehearsal::footage()
{
    const bool snowy=trial==Trial::Flurries;
    auto task=[&](Task k,int n=0){ list.push_back({k,n,nullptr}); };
    auto expect=[&](Page expected){ task(Check,int(expected)); };
    auto tap=[&](Act a){ task(Tap,int(a)); };
    auto use=[&](){ tap(Act::Use); };
    auto choose=[&](int n){ task(Select,n); use(); };
    auto walk=[&](Stop k){ expect(Page::Walk); task(Walk,int(k)); task(Face,int(k)); };
    auto visit=[&](Stop k){ walk(k); use(); };
    auto slip=[&](){ expect(Page::Slip); use(); };
    auto roll=[&](const char* name){ list.push_back({Roll,0,name}); };
    auto cut=[&](){ task(Roll); };
    auto stay=[&](int frames){ task(Beat,frames); };
    auto pan=[&](double azimuth,double pitch,int frames)
    { list.push_back({Sweep,frames,nullptr,azimuth,pitch}); };

    expect(Page::Title);
    if (!snowy)
    {
        roll("Catalogue");
        stay(99);
        cut();
    }
    choose(snowy ? 2 : 1);
    if (snowy) { expect(Page::Reset); choose(0); }
    expect(Page::Brief);
    use();
    expect(Page::Walk);
    roll(snowy?"FirstSnow":"Autumn");
    stay(8);
    task(Amble,85);
    stay(6);
    cut();
    walk(Stop::Entrance);
    if (snowy) use();
    else
    {
        pan(270.,-6.,1);
        roll("Threshold");
        stay(10);
        use();
        stay(8);
        task(Amble,66);
        stay(6);
        cut();
    }
    walk(Stop::Case);
    if (snowy) use();
    else
    {
        roll("Case");
        pan(0.,-27.,33);
        use();
        stay(62);
        cut();
    }
    slip();

    if (snowy)
    {
        visit(Stop::A);
        slip();
        expect(Page::Scope);
        pan(45.,3.,1);
        roll("WhiteLake");
        pan(73.,2.,108);
        stay(6);
        cut();
        tap(Act::ZoomIn);
        tap(Act::ZoomIn);
        task(Vane,3);
        task(Align,1);
        roll("WinterSignal");
        stay(42);
        use();
        stay(32);
        cut();
        tap(Act::Survey);
        expect(Page::Walk);
        task(StopHere);
        return;
    }

    walk(Stop::Tracks);
    roll("Impression");
    pan(59.,-54.,32);
    use();
    stay(60);
    cut();
    slip();
    visit(Stop::Phone);
    expect(Page::Switchboard);
    task(Select,1);
    roll("Exchange");
    stay(35);
    use();
    stay(87);
    cut();
    expect(Page::Talk);
    choose(0);
    expect(Page::Talk);
    use();
    tap(Act::Back);
    visit(Stop::Stove);
    slip();
    visit(Stop::Store);
    slip();
    visit(Stop::Blind);
    slip();
    task(Wild,0);
    tap(Act::Survey);
    expect(Page::Scope);
    task(FocusAnimal,0);
    use();
    tap(Act::Survey);
    visit(Stop::Lens);
    slip();
    task(Wild,1);
    tap(Act::Survey);
    expect(Page::Scope);
    task(FocusAnimal,1);
    roll("Chamois");
    list.push_back({Follow,82,nullptr,1.,0.});
    use();
    list.push_back({Follow,16,nullptr,1.,0.});
    cut();
    tap(Act::Survey);
    tap(Act::Pack);
    expect(Page::Pack);
    task(Select,2);
    roll("Filter");
    stay(28);
    tap(Act::Down);
    stay(58);
    cut();
    tap(Act::Back);

    visit(Stop::A);
    slip();
    expect(Page::Scope);
    pan(41.,4.,1);
    roll("Transit");
    pan(64.5,0.,72);
    stay(9);
    tap(Act::ZoomIn);
    stay(11);
    tap(Act::ZoomIn);
    task(Align,51);
    stay(13);
    use();
    stay(26);
    cut();
    tap(Act::Survey);
    visit(Stop::Slip);
    slip();
    visit(Stop::Motor);
    expect(Page::Drive);
    choose(0);
    expect(Page::Talk);
    choose(0);
    expect(Page::Talk);
    use();
    tap(Act::Back);
    visit(Stop::Valve);
    expect(Page::Gauge);
    roll("Governor");
    stay(9);
    for (int turn=0;turn<7;++turn) { tap(Act::Right); stay(8); }
    stay(23);
    cut();
    task(TurnGauge);
    use();
    slip();
    visit(Stop::B);
    expect(Page::Scope);
    tap(Act::ZoomIn);
    tap(Act::ZoomIn);
    task(Vane,0);
    pan(28.7,-.3,1);
    roll("Fix");
    task(Align,35);
    stay(9);
    use();
    stay(30);
    tap(Act::Map);
    stay(59);
    tap(Act::Focus);
    stay(34);
    tap(Act::Focus);
    stay(38);
    cut();
    expect(Page::Map);
    tap(Act::Back);
    tap(Act::Survey);

    visit(Stop::Motor);
    choose(1);
    slip();
    expect(Page::Drive);
    choose(2);
    expect(Page::Ride);
    stay(40);
    roll("Lift");
    stay(116);
    cut();
    stay(166);
    pan(19.,-9.,1);
    roll("Passage");
    pan(353.,-15.,128);
    cut();
    task(Hold,21);
    expect(Page::Walk);

    visit(Stop::Pump);
    expect(Page::Talk);
    choose(1);
    expect(Page::Talk);
    use();
    expect(Page::Lab);
    roll("Spring");
    stay(10);
    use();
    stay(56);
    cut();
    task(TopUp);
    tap(Act::Left);
    use();
    task(TopUp);
    tap(Act::Left);
    use();
    task(TopUp);
    task(Hold,3);
    tap(Act::Left);
    use();
    slip();

    tap(Act::Book);
    expect(Page::Book);
    task(Select,1);
    roll("FieldNotes");
    stay(37);
    tap(Act::Down);
    stay(62);
    cut();
    tap(Act::Back);
    visit(Stop::Stake);
    expect(Page::Inspect);
    roll("Seal");
    stay(21);
    for (int turn=0;turn<7;++turn) { tap(Act::Right); stay(4); }
    cut();
    // Stop before reading the other side or choosing a ruling.
    tap(Act::Back);
    expect(Page::Walk);
    task(StopHere);
}
}
