#include "editor/OverridesEditor.hpp"
#include "core/Game.hpp"
#include <stdexcept>
#ifndef __EMSCRIPTEN__
#include <FL/Fl.H>
#include <FL/Fl_Double_Window.H>
#include <FL/Fl_Input.H>
#include <FL/Fl_Button.H>
#include <FL/Fl_Box.H>
#include <FL/Fl_Menu_Bar.H>
#include <FL/Fl_Hold_Browser.H>
#include <FL/Fl_Tabs.H>
#include <FL/Fl_Choice.H>
#include <FL/Fl_Scroll.H>
#include <FL/Fl_Check_Button.H>
#include <FL/Fl_Text_Display.H>
#include <FL/Fl_Text_Buffer.H>
#include <FL/Fl_Native_File_Chooser.H>
#include <algorithm>
#include <charconv>
#include <chrono>
#include <cctype>
#include <functional>
#include <sstream>
#include <iomanip>
#include <vector>
#endif
namespace dw {
#ifndef __EMSCRIPTEN__
namespace {
struct EditorWindow:Fl_Double_Window {
    std::function<void()> layout;
    EditorWindow():Fl_Double_Window(1080,820,"Roughshod Game Tuning"){}
    void resize(int x,int y,int w,int h)override{Fl_Double_Window::resize(x,y,w,h);if(layout)layout();}
    int handle(int e)override {
        if(e==FL_SHORTCUT&&Fl::event_key()==FL_Escape)return 1;
        return Fl_Double_Window::handle(e);
    }
};
struct ValueInput:Fl_Input {
    std::string before;
    std::function<void()> selected;
    using Fl_Input::Fl_Input;
    int handle(int e)override {
        if(e==FL_FOCUS){before=value();if(selected)selected();}
        if(e==FL_KEYDOWN&&Fl::event_key()==FL_Escape){value(before.c_str());do_callback();return 1;}
        if(e==FL_KEYDOWN&&(Fl::event_key()==FL_Enter||Fl::event_key()==FL_KP_Enter)){do_callback();return 1;}
        return Fl_Input::handle(e);
    }
};
template<class Base> struct FocusControl:Base {
    using Base::Base;
    std::function<void()> selected;
    int handle(int e) override {if((e==FL_FOCUS||e==FL_PUSH)&&selected)selected();return Base::handle(e);}
};
std::string lower(std::string s){for(auto &c:s)c=char(std::tolower(static_cast<unsigned char>(c)));return s;}
std::string number(double v,bool asFloat=false){char buf[64];auto result=asFloat?std::to_chars(buf,buf+64,float(v)):std::to_chars(buf,buf+64,v);return std::string(buf,result.ptr);}
constexpr const char* tabsList[]={"Player & weapons","Enemies","Rooms","Loot","Items","Shops & services","View"};
}
struct OverridesEditor::Impl {
    Game *game=nullptr;
    EditorWindow window;
    Fl_Menu_Bar *menu;
    Fl_Box *connection,*base,*summary,*status,*help;
    Fl_Input *name,*search;
    Fl_Check_Button *changedOnly;
    Fl_Hold_Browser *results;
    Fl_Tabs *tabs;
    struct Page {Fl_Group *group;Fl_Scroll *scroll;Fl_Box *notice;Fl_Choice *section;Fl_Hold_Browser *selector=nullptr;Fl_Button *reset;std::vector<std::string> sections;};
    std::vector<Page> pages;
    Fl_Button *liveButton,*applyButton,*saveButton,*discardButton,*pauseButton,*openButton,*saveAsButton,*reviewButton,*closeButton;
    struct Row {
        const OverrideSetting *setting;size_t page;Fl_Box *label,*unit,*hint;
        ValueInput *input=nullptr;FocusControl<Fl_Check_Button> *check=nullptr;FocusControl<Fl_Choice> *choice=nullptr;
        Fl_Button *reset,*less=nullptr,*more=nullptr;
        Fl_Widget *control()const{return input?static_cast<Fl_Widget*>(input):check?static_cast<Fl_Widget*>(check):static_cast<Fl_Widget*>(choice);}
        std::vector<Fl_Widget*> widgets()const{std::vector<Fl_Widget*> out{label,unit,hint,control(),reset};if(input){out.push_back(less);out.push_back(more);}return out;}
    };
    std::vector<Row> rows;
    std::vector<size_t> resultRows;
    size_t selected=0;
    OverrideProfile working;
    std::string revision,feedback;
    std::filesystem::path file;
    std::optional<OverrideProfile> saved;
    std::chrono::steady_clock::time_point refreshed{};
    Fl_Double_Window reviewWindow{850,480,"Pending changes"};
    Fl_Text_Buffer reviewText;
    Fl_Text_Display *reviewDisplay;
    Impl() {
        Fl::scheme("none");Fl::background(212,208,200);Fl::background2(255,255,255);Fl::foreground(0,0,0);
#ifdef __linux__
        Fl::option(Fl::OPTION_FNFC_USES_GTK,false);Fl::option(Fl::OPTION_FNFC_USES_ZENITY,false);Fl::option(Fl::OPTION_FNFC_USES_KDIALOG,false);
#endif
        Fl::set_font(FL_HELVETICA,"Arial");
        reviewWindow.begin();reviewDisplay=new Fl_Text_Display(12,12,826,456);reviewDisplay->buffer(reviewText);reviewDisplay->wrap_mode(Fl_Text_Display::WRAP_AT_BOUNDS,0);reviewWindow.end();reviewWindow.resizable(reviewDisplay);
        window.color(fl_rgb_color(212,208,200));window.size_range(960,760);window.begin();
        menu=new Fl_Menu_Bar(0,0,1080,26);
        menu->add("&File/&Open experiment or preset...",FL_CTRL+'o',[](Fl_Widget*,void*p){static_cast<Impl*>(p)->load();},this);
        menu->add("&File/&Save experiment",FL_CTRL+'s',[](Fl_Widget*,void*p){static_cast<Impl*>(p)->save(false);},this);
        menu->add("&File/Save &as...",FL_CTRL+FL_SHIFT+'s',[](Fl_Widget*,void*p){static_cast<Impl*>(p)->save(true);},this);
        menu->add("&File/&Close",0,[](Fl_Widget*,void*p){static_cast<Impl*>(p)->close();},this);
        menu->add("&Edit/&Discard draft",0,[](Fl_Widget*,void*p){static_cast<Impl*>(p)->discard();},this);
        connection=new Fl_Box(14,32,710,22);connection->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE);
        base=new Fl_Box(14,56,710,22);base->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE);base->labelsize(12);
        pauseButton=new Fl_Button(880,32,180,28,"Pause game");pauseButton->callback([](Fl_Widget*,void*p){auto&s=*static_cast<Impl*>(p);if(s.game&&!s.game->exhibition->title){s.game->paused=!s.game->paused;s.updateStatus();}},this);
        name=new Fl_Input(75,90,600,28,"Profile:");name->maximum_size(80);name->when(FL_WHEN_CHANGED);name->callback(changed,this);
        openButton=new Fl_Button(695,90,110,28,"Open...");openButton->callback([](Fl_Widget*,void*p){static_cast<Impl*>(p)->load();},this);
        saveButton=new Fl_Button(815,90,110,28,"Save");saveButton->callback([](Fl_Widget*,void*p){static_cast<Impl*>(p)->save(false);},this);
        saveAsButton=new Fl_Button(935,90,125,28,"Save as...");saveAsButton->callback([](Fl_Widget*,void*p){static_cast<Impl*>(p)->save(true);},this);
        search=new Fl_Input(135,130,650,28,"Search all settings:");search->when(FL_WHEN_CHANGED);search->callback([](Fl_Widget*,void*p){static_cast<Impl*>(p)->layout(true);},this);
        changedOnly=new Fl_Check_Button(825,130,235,28,"Changed from baseline only");changedOnly->callback([](Fl_Widget*,void*p){static_cast<Impl*>(p)->layout(true);},this);
        results=new Fl_Hold_Browser(14,164,1046,72);
        results->callback([](Fl_Widget*,void*p){auto&s=*static_cast<Impl*>(p);const int n=s.results->value();if(n>0&&size_t(n)<=s.resultRows.size())s.selectResult(s.resultRows[size_t(n-1)]);},this);
        tabs=new Fl_Tabs(14,170,1046,386);tabs->begin();
        for(size_t i=0;i<7;++i){
            Page page;page.group=new Fl_Group(14,200,1046,356,i==0?"Player && weapons":i==5?"Shops && services":tabsList[i]);page.group->labelsize(13);page.group->begin();
            page.section=new Fl_Choice(95,204,400,28,"Group:");
            for(const auto&f:overrideSettings())if(std::string(f.category)==tabsList[i]&&std::find(page.sections.begin(),page.sections.end(),f.group)==page.sections.end())page.sections.emplace_back(f.group);
            if(i==3)page.sections={"Room-clear rewards","Extra dynamite","Pickups and chests","Treasure pool"};
            for(const auto&label:page.sections)page.section->add(label.c_str());page.section->value(0);
            page.section->callback([](Fl_Widget*,void*p){auto&s=*static_cast<Impl*>(p);s.layout(true);s.selectFirst();},this);
            page.reset=new Fl_Button(850,204,180,28,"Reset this group");page.reset->callback([](Fl_Widget*w,void*p){auto&s=*static_cast<Impl*>(p);for(size_t i=0;i<s.pages.size();++i)if(s.pages[i].reset==w){const auto&pg=s.pages[i];for(auto&r:s.rows)if(r.page==i&&r.setting->group==pg.sections[size_t(pg.section->value())])s.resetRow(r);}s.syncRange();s.feedback.clear();s.refresh();s.layout();},this);
            if(i==1||i==4){
                page.selector=new Fl_Hold_Browser(22,242,205,310);page.selector->textsize(13);
                for(const auto&label:page.sections)page.selector->add(label.c_str());page.selector->value(1);
                page.selector->callback([](Fl_Widget*w,void*p){auto&s=*static_cast<Impl*>(p);for(auto&pg:s.pages)if(pg.selector==w&&pg.selector->value()>0){pg.section->value(pg.selector->value()-1);s.layout(true);s.selectFirst();}},this);
            }
            page.scroll=new Fl_Scroll(18,240,1038,312);page.scroll->type(Fl_Scroll::VERTICAL);page.scroll->begin();
            for(const auto&f:overrideSettings())if(std::string(f.category)==tabsList[i]){
                Row r{};r.setting=&f;r.page=i;
                r.label=new Fl_Box(30,250,265,26,f.label);r.label->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE);
                if(f.kind==OverrideValueKind::Boolean){r.check=new FocusControl<Fl_Check_Button>(300,250,190,26,f.readOnly?"Disabled in this mode":"Enabled");}
                else if(f.kind==OverrideValueKind::Choice){r.choice=new FocusControl<Fl_Choice>(300,250,255,26);r.choice->add(f.choices);}
                else {r.input=new ValueInput(300,250,125,26);r.input->type(f.kind==OverrideValueKind::Integer?FL_INT_INPUT:FL_FLOAT_INPUT);r.input->when(FL_WHEN_CHANGED);r.input->color(FL_WHITE);r.input->selection_color(FL_DARK_BLUE);r.less=new Fl_Button(430,250,27,26,"-");r.more=new Fl_Button(460,250,27,26,"+");}
                r.control()->callback(fieldChanged,this);r.control()->tooltip(f.help);
                r.unit=new Fl_Box(565,250,330,26);r.unit->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE);r.unit->labelsize(12);r.unit->copy_label((std::string(f.units)+"  |  "+f.timing).c_str());
                r.reset=new Fl_Button(965,250,85,26,"Reset");
                if(f.readOnly){r.control()->deactivate();r.reset->deactivate();if(r.less)r.less->deactivate();if(r.more)r.more->deactivate();}
                r.hint=new Fl_Box(30,278,980,20);r.hint->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE);r.hint->labelsize(12);
                const std::string explanation=f.help;r.hint->copy_label(explanation.substr(0,explanation.find('.')+1).c_str());rows.push_back(r);
            }
            page.notice=new Fl_Box(30,320,980,75);page.notice->align(FL_ALIGN_LEFT|FL_ALIGN_TOP|FL_ALIGN_INSIDE|FL_ALIGN_WRAP);page.notice->labelsize(13);
            page.notice->copy_label(i==1?"Select an enemy on the left. Search also accepts original controller names. Common health covers other supported ordinary enemies.":i==2?"Boss health and behavior are in Enemies. Boss selection requires a floor rebuild.":i==3?"Reward gates permit random categories; they do not guarantee drops.":i==4?"Select an item on the left. Effects require ownership; Apply never grants an item or refills charges.":i==5?"Prices affect future purchases. Stock changes require Apply & rebuild. TEST choices force future outcomes; paid cycles keep their rules.":i==0?"Base player stats still receive owned-item modifiers. New shots and charges use their selected birth values.":i==6?"View settings change rendering after Apply and are included in saved experiments. Audio, fullscreen and river generation keep their separate controls.":"Select a group to edit its settings.");
            page.scroll->end();page.group->end();pages.push_back(page);
        }
        tabs->end();tabs->value(pages[0].group);tabs->callback([](Fl_Widget*,void*p){static_cast<Impl*>(p)->selectFirst();},this);
        for(size_t i=0;i<rows.size();++i){auto&r=rows[i];auto selectedField=[this,i]{selected=i;helpText();};if(r.input)r.input->selected=selectedField;else if(r.check)r.check->selected=selectedField;else r.choice->selected=selectedField;
            r.reset->callback([](Fl_Widget*w,void*p){auto&s=*static_cast<Impl*>(p);for(auto&r:s.rows)if(r.reset==w)s.resetRow(r);s.syncRange();s.feedback.clear();s.refresh();s.layout();},this);
            if(r.input){r.less->callback(step,this);r.more->callback(step,this);}
        }
        help=new Fl_Box(14,570,1046,120);help->box(FL_DOWN_BOX);help->color(FL_WHITE);help->align(FL_ALIGN_LEFT|FL_ALIGN_TOP|FL_ALIGN_INSIDE|FL_ALIGN_WRAP);help->labelsize(13);
        summary=new Fl_Box(14,700,890,38);summary->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE|FL_ALIGN_WRAP);summary->labelsize(12);
        reviewButton=new Fl_Button(925,700,135,28,"Review changes");reviewButton->callback([](Fl_Widget*,void*p){static_cast<Impl*>(p)->review();},this);
        discardButton=new Fl_Button(475,748,155,32,"Discard pending");discardButton->callback([](Fl_Widget*,void*p){static_cast<Impl*>(p)->discard();},this);
        liveButton=new Fl_Button(435,748,185,32,"Apply live changes only");liveButton->callback([](Fl_Widget*,void*p){static_cast<Impl*>(p)->apply(true);},this);
        applyButton=new Fl_Button(640,748,280,32,"Apply changes");applyButton->callback([](Fl_Widget*,void*p){static_cast<Impl*>(p)->apply();},this);
        closeButton=new Fl_Button(930,748,130,32,"Close");closeButton->callback([](Fl_Widget*,void*p){static_cast<Impl*>(p)->close();},this);
        status=new Fl_Box(14,790,1046,23);status->box(FL_DOWN_BOX);status->align(FL_ALIGN_LEFT|FL_ALIGN_INSIDE);status->labelsize(12);
        window.end();window.callback([](Fl_Widget*,void*p){static_cast<Impl*>(p)->close();},this);window.layout=[this]{layout();};window.resizable(tabs);layout();
    }
    ~Impl(){reviewDisplay->buffer(nullptr);}
    void close(){reviewWindow.hide();window.hide();}
    Row* row(const std::string&id){for(auto&r:rows)if(id==r.setting->id)return &r;return nullptr;}
    void setField(Row&r,double v){if(r.input)r.input->value(r.setting->format(v).c_str());else if(r.check)r.check->value(int(v));else r.choice->value(int(v));}
    double readField(const Row&r)const {
        if(r.check)return r.check->value();if(r.choice)return r.choice->value();
        const std::string text=r.input->value();double v=0;const auto parsed=std::from_chars(text.data(),text.data()+text.size(),v);
        if(parsed.ec!=std::errc{}||parsed.ptr!=text.data()+text.size()||text.empty())throw std::runtime_error(std::string(r.setting->label)+": enter a number");return v;
    }
    void syncRange(){
        if(auto*mode=row("view.fps_mode")){
            auto&cap=*row("view.fps_cap");const bool uncapped=mode->choice->value()==1;
            if(uncapped){cap.input->value("Uncapped");cap.input->deactivate();cap.less->deactivate();cap.more->deactivate();}
            else {if(std::string(cap.input->value())=="Uncapped")cap.input->value("60");cap.input->activate();cap.less->activate();cap.more->activate();}
        }
        auto*mode=row("room_size_mode");if(!mode||!game)return;const bool automatic=mode->choice->value()==0;const auto bounds=game->roomSizeRange();
        for(const auto&id:{"room_min_half_tiles","room_max_half_tiles"}){auto&r=*row(id);if(automatic){r.input->value("Automatic");r.input->deactivate();r.less->deactivate();r.more->deactivate();}else {if(std::string(r.input->value())=="Automatic")r.input->value(number(2*(std::string(id)=="room_min_half_tiles"?bounds.first:bounds.second)).c_str());r.input->activate();r.less->activate();r.more->activate();}}
        auto&injury=*row("inventory_bombs.self_damage_half_hearts");const bool autoInjury=row("inventory_bombs.self_damage_mode")->choice->value()==0;
        if(autoInjury){injury.input->value("Automatic");injury.input->deactivate();injury.less->deactivate();injury.more->deactivate();}
        else {if(std::string(injury.input->value())=="Automatic"){double damage=working.balance->inventoryBombs.damage;try{damage=readField(*row("inventory_bombs.damage"));}catch(...){}injury.input->value(number(InventoryBombTuning::sourceSelfDamage(float(damage))/2.).c_str());}injury.input->activate();injury.less->activate();injury.more->activate();}
    }
    void resetRow(Row&r){
        const std::string id=r.setting->id;
        if(id=="room_size_mode"||id=="room_min_half_tiles"||id=="room_max_half_tiles"){for(const auto*name:{"room_size_mode","room_min_half_tiles","room_max_half_tiles"})setField(*row(name),working.baselineValue(name));}
        else if(id=="view.fps_mode"||id=="view.fps_cap"){for(const auto*name:{"view.fps_mode","view.fps_cap"})setField(*row(name),working.baselineValue(name));}
        else if(id=="inventory_bombs.self_damage_mode"||id=="inventory_bombs.self_damage_half_hearts"){for(const auto*name:{"inventory_bombs.self_damage_mode","inventory_bombs.self_damage_half_hearts"})setField(*row(name),working.baselineValue(name));}
        else if(!r.setting->readOnly)setField(r,working.baselineValue(id));
    }
    void selectFirst(){selected=rows.size();for(size_t i=0;i<rows.size();++i){const auto&r=rows[i];const auto&pg=pages[r.page];if(pg.group==tabs->value()&&r.label->visible()){selected=i;break;}}helpText();}
    void selectResult(size_t n){selected=n;auto&r=rows[n];auto&pg=pages[r.page];for(size_t i=0;i<pg.sections.size();++i)if(pg.sections[i]==r.setting->group){pg.section->value(int(i));if(pg.selector)pg.selector->value(int(i)+1);}tabs->value(pg.group);layout(true);pg.scroll->scroll_to(0,std::max(0,r.label->y()-pg.scroll->y()-10));r.control()->take_focus();helpText();}
    static void changed(Fl_Widget*,void*p){auto&s=*static_cast<Impl*>(p);s.feedback.clear();s.refresh();}
    static void fieldChanged(Fl_Widget*w,void*p){auto&s=*static_cast<Impl*>(p);for(size_t i=0;i<s.rows.size();++i)if(s.rows[i].control()==w){s.selected=i;if(std::string(s.rows[i].setting->id)=="room_size_mode"||std::string(s.rows[i].setting->id)=="inventory_bombs.self_damage_mode"||std::string(s.rows[i].setting->id)=="view.fps_mode")s.syncRange();break;}s.feedback.clear();s.refresh();}
    static void step(Fl_Widget*w,void*p){auto&s=*static_cast<Impl*>(p);try{for(auto&r:s.rows)if(w==r.less||w==r.more){const auto&f=*r.setting;const double lowerBound=(std::string(f.id)=="room_min_half_tiles"||std::string(f.id)=="room_max_half_tiles")?10:std::string(f.id)=="inventory_bombs.self_damage_half_hearts"?0:f.minimum;const double v=std::clamp(s.readField(r)+(w==r.more?1:-1)*f.step,lowerBound,f.maximum);s.setField(r,v);}s.feedback.clear();s.refresh();}catch(const std::exception&e){s.feedback=e.what();s.refresh();}}
    OverrideProfile draft()const {
        auto p=working;p.name=name->value();
        for(const auto&r:rows){const std::string id=r.setting->id;if(id=="view.fps_cap"&&p.view->frameCap==0)continue;if(id=="inventory_bombs.self_damage_half_hearts"&&p.balance->inventoryBombs.selfDamageHalfHearts<0)continue;if((id=="room_min_half_tiles"||id=="room_max_half_tiles")&&!p.balance->roomMinHalfTiles)continue;const double v=readField(r);if(v!=working.value(id))p.setValue(id,v);}
        p.validate();return p;
    }
    void fields(const OverrideProfile&p){name->value(p.name.c_str());for(auto&r:rows)setField(r,p.value(r.setting->id));syncRange();}
    void discard(){working=game->currentOverrides();revision=game->overrideEditRevision();fields(working);feedback.clear();refresh();layout();}
    void layout(bool resetScroll=false){
        const int w=window.w(),h=window.h();menu->resize(0,0,w,26);connection->resize(14,32,w-220,22);base->resize(14,56,w-28,22);pauseButton->resize(w-194,32,180,28);
        name->resize(75,90,w-480,28);openButton->resize(w-365,90,110,28);saveButton->resize(w-245,90,110,28);saveAsButton->resize(w-125,90,111,28);
        search->resize(135,130,w-400,28);changedOnly->resize(w-250,130,236,28);
        const auto term=lower(search->value());const bool filtered=!term.empty()||changedOnly->value();const int top=filtered?244:170,ht=h-462-(filtered?74:0);
        results->clear();resultRows.clear();results->resize(14,164,w-28,72);if(filtered)results->show();else results->hide();tabs->resize(14,top,w-28,ht);
        std::optional<OverrideProfile> d;try{if(game)d=draft();}catch(...){}
        for(size_t i=0;i<pages.size();++i){auto&pg=pages[i];const bool groups=pg.sections.size()>1;const bool enemyList=pg.selector!=nullptr;const int oldScroll=resetScroll?0:std::max(0,pg.scroll->yposition());pg.scroll->scroll_to(0,0);
            pg.group->resize(14,top+30,w-28,ht-30);pg.section->resize(95,top+36,400,28);pg.reset->resize(w-210,top+36,180,28);
            if(groups){if(enemyList)pg.section->hide();else pg.section->show();pg.reset->show();if(filtered){pg.section->deactivate();pg.reset->deactivate();}else{pg.section->activate();pg.reset->activate();}}else{pg.section->hide();pg.reset->hide();}
            const int scrollTop=top+(groups?72:34);const int left=enemyList?225:0;pg.scroll->resize(18+left,scrollTop,w-36-left,top+ht-scrollTop-4);if(enemyList){pg.selector->resize(22,scrollTop,205,pg.scroll->h());if(filtered)pg.selector->deactivate();else pg.selector->activate();}int y=scrollTop+10;
            for(size_t n=0;n<rows.size();++n){auto&r=rows[n];if(r.page!=i)continue;const auto&f=*r.setting;
                const bool match=term.empty()||lower(std::string(f.id)+" "+f.category+" "+f.group+" "+f.label+" "+f.keywords+" "+f.help).find(term)!=std::string::npos;
                const bool generated=game&&game->run&&game->run->arena.isCanyonFloor();
                const bool available=generated?std::string(f.id)!="route_length_scale"&&
                    (std::string(f.id)!="canyon.growth"||game->canyonExpedition()):!std::string(f.id).starts_with("canyon.");
                const bool show=available&&match&&(!changedOnly->value()||!d||d->value(f.id)!=d->baselineValue(f.id))&&(filtered||!groups||pg.sections[size_t(pg.section->value())]==f.group);
                for(auto*v:r.widgets()){if(show)v->show();else v->hide();}if(!show)continue;
                if(filtered){results->add((std::string(f.category)+" / "+f.group+" / "+f.label).c_str());resultRows.push_back(n);}
                const int controlX=enemyList?430:300;r.label->resize(30+left,y,enemyList?170:265,26);r.control()->resize(controlX,y,r.input?125:255,26);if(r.input){r.less->resize(controlX+130,y,27,26);r.more->resize(controlX+160,y,27,26);}
                const int unitX=r.input?(enemyList?630:500):(enemyList?695:565);r.unit->resize(unitX,y,w-unitX-135,26);r.reset->resize(w-115,y,85,26);r.hint->resize(30+left,y+28,w-70-left,20);y+=53;
            }
            pg.notice->resize(30+left,y+8,w-80-left,70);pg.scroll->scroll_to(0,std::min(oldScroll,std::max(0,y+78-scrollTop-pg.scroll->h())));pg.scroll->redraw();
        }
        if(filtered&&resultRows.empty())results->add("No settings match. Try a public name, stored ID or description.");
        help->resize(14,h-268,w-28,136);summary->resize(14,h-126,w-190,40);reviewButton->resize(w-165,h-122,151,28);
        discardButton->resize(w-785,h-72,130,32);liveButton->resize(w-645,h-72,185,32);applyButton->resize(w-450,h-72,260,32);closeButton->resize(w-180,h-72,166,32);status->resize(14,h-30,w-28,23);window.redraw();
    }
    void helpText(){
        if(!game||rows.empty())return;
        if(selected>=rows.size()){help->copy_label("No setting selected. Clear search or Changed from baseline only to see this group.\nApplied settings are included when you save an experiment; unapplied drafts are excluded.");return;}
        const auto&f=*rows[selected].setting;
        std::string text=std::string(f.label)+"  -  "+f.timing+"\n"+f.help;
        text+="\nBase: "+f.format(working.baselineValue(f.id))+"   Applied: "+f.format(game->currentOverrides().value(f.id));
        if(f.readOnly)text+="   Read-only mode restriction.";
        else if(f.kind==OverrideValueKind::Decimal||f.kind==OverrideValueKind::Integer){const double lo=(std::string(f.id)=="room_min_half_tiles"||std::string(f.id)=="room_max_half_tiles")?10:std::string(f.id)=="inventory_bombs.self_damage_half_hearts"?0:f.minimum;text+="   Allowed: "+number(lo)+" to "+number(f.maximum)+" "+f.units+"   Step: "+number(f.step);}
        if(std::string(f.group)=="Dynamite"){try{text+="\nDraft result: "+draft().dynamiteSummary();}catch(...){}text+="\nOrdinary charges only; special item bombs retain their own rules.";}
        const auto context=game->overrideSettingContext(f.id);if(!context.empty())text+="\n"+context;
        text+="\nReset edits the draft. Apply is required; applied settings survive retry.";help->copy_label(text.c_str());
    }
    void updateStatus(){if(!game)return;connection->copy_label(("Short development | Seed "+game->seedText+" | "+(game->paused?"Paused":"Running")+" | Changes wait for Apply").c_str());base->copy_label(("Selected baseline: "+working.baseRevision).c_str());pauseButton->label(game->paused?"Resume game":"Pause game");if(game->exhibition&&game->exhibition->title)pauseButton->deactivate();else pauseButton->activate();refresh();}
    void refresh(){
        if(!game)return;
        helpText();
        try{const auto d=draft(),current=game->currentOverrides();const auto changes=d.changesFrom(current);const bool pending=d!=current;const bool rebuild=game->overridesNeedRebuild(d);const bool stale=game->overrideEditRevision()!=revision;const auto live=game->liveOverrides(d);const bool hasLive=live.balance->json()!=current.balance->json()||live.extraDynamiteChance!=current.extraDynamiteChance||live.view!=current.view;
            if(rebuild&&hasLive&&!stale)liveButton->activate();else liveButton->deactivate();
            const auto forced=d.forcedOptions();base->copy_label(("Selected baseline: "+working.baseRevision+(forced.empty()?"":" | TEST OPTIONS ACTIVE ("+std::to_string(forced.size())+"). See Review.")).c_str());
            applyButton->copy_label(((rebuild?"Apply && rebuild floor (":"Apply changes (")+std::to_string(changes.size())+")").c_str());
            if(pending&&!stale)applyButton->activate();else applyButton->deactivate();
            for(auto*b:{saveButton,saveAsButton}){if(pending||stale)b->deactivate();else b->activate();}
            std::string line=std::to_string(changes.size())+" pending changes. "+(rebuild?"Rebuild resets encounters and pickups; retains player/build.":"Map stays intact. See each field for timing.");
            if(game->hasPendingMapChanges()&&!rebuild)line+=" A separate legacy map draft remains unapplied (excluded from Save).";
            summary->copy_label(line.c_str());
            const auto state=stale?"Game settings changed. Discard pending to refresh.":pending?"Pending. Apply to use these settings; Save is available afterwards.":saved&&*saved==d?"Saved: "+file.string():"Applied; unsaved. Save one experiment file for the next launch.";
            status->labelcolor(stale?FL_DARK_RED:FL_BLACK);status->copy_label((feedback.empty()?state:feedback).c_str());
        }catch(const std::exception&e){liveButton->deactivate();applyButton->deactivate();saveButton->deactivate();saveAsButton->deactivate();status->labelcolor(FL_DARK_RED);status->copy_label(e.what());summary->copy_label("Invalid draft. Correct the indicated field, including fields on other tabs. Nothing has been applied.");}window.redraw();
    }
    void review(){try{const auto d=draft();std::string text=game->overridesNeedRebuild(d)?"APPLY WILL REBUILD THE FLOOR: encounters and pickups reset; player/build retained.\n\n":"Live/event changes; no floor rebuild.\n\n";for(const auto&change:d.changesFrom(game->currentOverrides()))text+=change+"\n\n";if(d.balance&&(d.balance->inventoryBombs.custom()||game->balancePreset.inventoryBombs.custom()))text+="ORDINARY DYNAMITE AFTER APPLY:\n"+d.dynamiteSummary()+"\nLit charges keep their birth settings.\n\n";if(!d.forcedOptions().empty()){text+="TEST OPTIONS IN THIS DRAFT:\n";for(const auto&choice:d.forcedOptions())text+=choice+"\n";}reviewText.text(text.c_str());reviewWindow.show();}catch(const std::exception&e){feedback=e.what();refresh();}}
    void apply(bool liveOnly=false){try{const auto d=draft();game->applyOverrides(d,revision,liveOnly);working=liveOnly?d:game->currentOverrides();revision=game->overrideEditRevision();fields(working);reviewWindow.hide();feedback=liveOnly?"Live settings applied. The map draft is still pending; Review then Apply & rebuild, or Discard it.":"Applied. Retry keeps these settings; Save to reuse on a later launch.";refresh();layout();}catch(const std::exception&e){feedback=e.what();refresh();}}
    void load(){try{
        Fl_Native_File_Chooser chooser;chooser.title("Open experiment or old balance preset");chooser.type(Fl_Native_File_Chooser::BROWSE_FILE);chooser.filter("JSON profiles\t*.json");const auto folder=CampaignStore::defaultPath().parent_path()/"overrides";std::filesystem::create_directories(folder);chooser.directory(folder.string().c_str());if(chooser.show()!=0)return;
        const auto loaded=OverrideProfile::load(chooser.filename());working=game->prepareOverrides(loaded);revision=game->overrideEditRevision();fields(working);file.clear();saved.reset();
        feedback=loaded.importedBalance?"Old preset imported as draft; current View settings retained and offerings disabled. Save as a new experiment after Apply.":!loaded.view?"Old experiment loaded as draft; current View settings retained. Apply, then Save as a new experiment.":"Loaded as draft. Review differences, then Apply. Save uses a new file until you choose a destination.";refresh();layout();
    }catch(const std::exception&e){feedback=e.what();refresh();}}
    void save(bool saveAs){try{
        const auto p=draft();if(p!=game->currentOverrides()||revision!=game->overrideEditRevision())throw std::runtime_error("Apply or discard pending changes before saving.");auto target=file;
        if(saveAs||target.empty()){Fl_Native_File_Chooser chooser;chooser.title("Save experiment (baseline and applied settings)");chooser.type(Fl_Native_File_Chooser::BROWSE_SAVE_FILE);chooser.options(Fl_Native_File_Chooser::SAVEAS_CONFIRM|Fl_Native_File_Chooser::USE_FILTER_EXT);chooser.filter("Experiment\t*.json");const auto folder=CampaignStore::defaultPath().parent_path()/"overrides";std::filesystem::create_directories(folder);chooser.directory(folder.string().c_str());chooser.preset_file((folder/"experiment.json").string().c_str());if(chooser.show()!=0)return;target=chooser.filename();if(target.extension().empty())target+=".json";}
        p.save(target);file=target;saved=p;feedback="Saved: "+target.string();refresh();
    }catch(const std::exception&e){feedback=e.what();refresh();}}
};
OverridesEditor::OverridesEditor():impl_(std::make_unique<Impl>()){}
OverridesEditor::~OverridesEditor()=default;
void OverridesEditor::show(Game &game){impl_->game=&game;if(!impl_->window.shown())impl_->discard();impl_->window.show();impl_->window.take_focus();impl_->updateStatus();}
void OverridesEditor::poll(Game &game){impl_->game=&game;if(impl_->window.shown()){Fl::check();const auto now=std::chrono::steady_clock::now();if(now-impl_->refreshed>std::chrono::milliseconds(200)){impl_->refreshed=now;impl_->updateStatus();}}}
bool OverridesEditor::visible()const{return impl_->window.shown();}
#else
struct OverridesEditor::Impl{};
OverridesEditor::OverridesEditor()=default;OverridesEditor::~OverridesEditor()=default;
void OverridesEditor::show(Game &){throw std::runtime_error("The override window requires a desktop build");}
void OverridesEditor::poll(Game &){}bool OverridesEditor::visible()const{return false;}
#endif
}
