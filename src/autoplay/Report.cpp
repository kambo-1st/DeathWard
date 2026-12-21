#include "autoplay/Report.hpp"
#include <fstream>
#include <string_view>

namespace dw::autoplay {
namespace {
std::ofstream create(const std::filesystem::path &path) {
    std::ofstream out;
    out.exceptions(std::ios::failbit|std::ios::badbit);
    out.open(path);
    return out;
}

// Scalar fields here are game-generated numbers, enum labels and relative
// paths. Errors and free-form preset names stay in the JSON record.
void fields(std::ostream &out,const Json &data,std::initializer_list<const char *> keys) {
    for(auto key:keys) {
        out<<',';
        if(!data.contains(key))continue;
        const auto &v=data.at(key);
        if(v.is_string())out<<v.get_ref<const std::string &>();
        else out<<v;
    }
}
void tables(const std::filesystem::path &root,const Json &pairs) {
    auto csv=create(root/"pairs.csv");
    auto rooms=create(root/"rooms.csv");
    csv<<"pair,world,behavior,player,layout_match,population_match,player_match,hp_match,control_identical,failed,matched_until_choice,split_tick,split_room,split_floor";
    for(auto side:{"A","B"})
        for(auto key:{"outcome","boss","clears","ticks","combat","lost","healed","shots","dodges","charges","spent","health","trace","profile",
                      "crossings","active_uses","second_choices","menus","end_room","end_floor","floors_completed","floor_target","expedition_floors"})
            csv<<','<<side<<'_'<<key;
    csv<<"\n";
    rooms<<"pair,world,behavior,player,side,floor,room,boss,entries,deaths,ticks,combat,lost,charges,spent\n";
    size_t index=0;
    for(const auto &pair:pairs) {
        csv<<++index;
        fields(csv,pair,{"world","behavior","player"});
        fields(csv,pair.value("start",Json{}),{"layout","population","player","initial_hp_equal"});
        fields(csv,pair,{"identical"});
        csv<<','<<pair.value("failed",false);
        fields(csv,pair,{"matched_until_choice","split_tick","split_room","split_floor"});
        for(auto side:{"A","B"}) {
            const auto &run=pair.at(side);
            fields(csv,run,{"outcome","boss","clears","ticks","combat","lost","healed","shots","dodges","charges",
                            "spent","health","trace","profile","crossings","active_uses","second_choices","menus","end_room","end_floor","floors_completed","floor_target","expedition_floors"});
            if(run.contains("visits"))for(const auto &visit:run.at("visits")) {
                rooms<<index;
                fields(rooms,pair,{"world","behavior","player"});
                rooms<<','<<side;
                fields(rooms,visit,{"floor","room","boss","entries","deaths","ticks","combat","lost","charges","spent"});
                rooms<<'\n';
            }
        }
        csv<<'\n';
    }
    csv.close();
    rooms.close();
}
} // namespace

void writeReport(const std::filesystem::path &root,const Json &manifest,const Json &pairs) {
    tables(root,pairs);
    auto html=create(root/"report.html.part");
    html<<R"HTML(<!doctype html>
<html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Roughshod | First-floor comparison</title>
<style>
*{box-sizing:border-box}body{margin:0;color:#222f31;background:#f5f2ea;font:15px/1.5 system-ui,sans-serif}
header{background:#162e31;color:#f7f0dd;border-top:5px solid #e59751}main,header>div{max-width:1220px;margin:auto;padding:26px 4%}
h1,h2,p{margin:0 0 10px}h1{font:700 clamp(29px,4vw,46px) Georgia,serif;letter-spacing:-.03em}
h2{font-size:21px;margin-top:27px}small,.hint{color:#546564;font-size:13px}header p{color:#bed3cb}
label,b,th,summary{font-weight:650}summary{cursor:pointer}a{color:#006860;text-underline-offset:3px}
nav,.flex{display:flex;flex-wrap:wrap;gap:14px;align-items:center}nav a,header b{color:#f6bf80}
nav{font-size:14px}header b{font-size:12px;letter-spacing:.18em}
.scroll{overflow:auto;background:#fffdf9;border:1px solid #ddd7c9;border-radius:6px;margin:12px 0}
table{width:100%;border-collapse:collapse;font-variant-numeric:tabular-nums;white-space:nowrap}
th,td{text-align:right;padding:10px 12px;border-bottom:1px solid #e4e0d8}th{background:#e8e7dd;color:#385153;font-size:13px}
th:first-child,td:first-child{text-align:left}tbody tr:last-child td{border:0}tr:hover td{background:#fff7e8}
select,input{font:inherit;background:white;padding:5px 8px;border:1px solid #aeb9b6;border-radius:4px}input{width:10em}
.good,.bad,.warn{font-weight:700}.good{color:#007067}.bad{color:#a33620}.warn{color:#905200}
#note{padding:14px 18px;background:#fffdf9;border-left:4px solid #b05d22}
details{margin:16px 0}code{overflow-wrap:anywhere}#list{max-height:620px}#list th{position:sticky;top:0}
footer{padding-top:18px;margin-top:24px;border-top:1px solid #cecbbd}ul{margin:6px 0}
</style>
<header><div><b>ROUGHSHOD &nbsp; / &nbsp; AUTOPLAY</b><h1>First-floor comparison</h1>
<p id="subtitle"></p><nav><a href="A.json">A &middot; Baseline</a><a href="B.json">B &middot; Candidate</a>
<a href="experiment.json">Experiment</a><a href="pairs.csv">Pairs CSV</a><a href="rooms.csv">Rooms CSV</a></nav></div></header>
<main><div id="note"></div>
<section id="strategy" hidden>
<h2>When did the choice matter?</h2>
<p class="hint">Only validated pairs count here. The last four columns cover pairs that chose different upgrades. Changes are B minus A. An early death can reduce both damage and combat time.</p>
<div class="scroll"><table><thead><tr><th>Player</th><th>Pairs</th><th>Reached menu</th><th>Chose differently</th><th>A finished</th><th>B finished</th><th>Δ lost (half-hearts)</th><th>Δ combat (s)</th></tr></thead><tbody id="choices"></tbody></table></div>
</section>
<h2>How often did they finish?</h2>
<p class="hint">Each row compares the same worlds and behavior seeds. The change is B minus A in percentage points.</p>
<div class="scroll"><table><thead><tr><th>Player</th><th>Pairs</th><th>A finished</th><th>B finished</th><th>Change</th><th>95% interval</th><th>B only</th><th>A only</th></tr></thead><tbody id="wins"></tbody></table></div>
<p class="hint" id="uncertainty"></p>
<h2>Where did runs end?</h2>
<div class="scroll"><table><thead><tr><th>Player</th><th>Side</th><th>Boss reached</th><th>Finished</th><th>Deaths</th><th>Blocked</th><th>Timeouts</th><th>Other</th><th>Errors</th></tr></thead><tbody id="stops"></tbody></table></div>
<h2>What did each attempt cost?</h2>
<p class="hint">Means include early deaths. A shorter fight can also mean an earlier death. Health lost is measured in half-hearts.</p>
<div class="scroll"><table><thead><tr><th>Player</th><th>Side</th><th>Starts measured</th><th>Lost</th><th>Healed</th><th>Combat (s)</th><th>Total (s)</th><th>Shots</th><th>Dodges</th><th>Coins spent</th><th>Dynamite</th><th>Canoe trips</th><th>Active uses</th><th>Second choices</th></tr></thead><tbody id="costs"></tbody></table></div>
<h2>Inspect the pairs</h2>
<div class="flex"><label>Player <select id="who"><option value="">All</option></select></label>
<label>World <input id="seed" inputmode="numeric" placeholder="All seeds"></label>
<label>Result <select id="filter"><option value="">All</option><option value="swing">One side finished</option><option value="loss">Any death</option><option value="issue">Blocked, timeout or error</option><option value="start">Different starts</option></select></label>
<span id="count"></span></div>
<p class="hint">Open either outcome for its input trace. Pair numbers link to room visits, initial enemy HP and both profile files.</p>
<div id="list" class="scroll"><table><thead><tr><th>Pair</th><th>World</th><th>Behavior</th><th>Player</th><th>A</th><th>B</th><th>Lost A / B</th><th>Combat (s) A / B</th><th>Start</th><th>Cleared floors A / B</th><th>Last floor A / B</th><th>Last room A / B</th><th id="split" hidden>First different choice</th></tr></thead><tbody id="runs"></tbody></table></div>
<footer class="hint">These players are synthetic. Human difficulty requires separate calibration. <a href="manifest.json">Build and settings</a></footer>
</main>
<script type="application/json" id="data">)HTML";
    Json data={{"manifest",manifest},{"pairs",Json::array()}};
    for(auto pair:pairs) {
        // Preserve the full decimal form of 64-bit seeds in browsers.
        for(auto key:{"world","behavior"})pair[key]=pair.at(key).dump();
        for(auto side:{"A","B"})for(auto key:{"population","visits","start"})pair[side].erase(key);
        data["pairs"].push_back(std::move(pair));
    }
    // A profile name or error message can contain HTML, including a closing script tag.
    for(char c:data.dump(-1,' ',true,Json::error_handler_t::replace)) {
        if(c=='<')html<<"\\u003c";
        else html<<c;
    }
    html<<R"HTML(</script>
<script>
"use strict";
const el=id=>document.getElementById(id);
const {manifest:m,pairs}=JSON.parse(el("data").textContent);
const strategy=m.config.comparison==="reward_choice";
const names=[...new Set(pairs.map(p=>p.player))];
const sum=(list,f)=>list.reduce((s,x)=>s+Number(f(x)),0);
const scope=m.config.floors||1;
if(scope!==1){
  const title=scope==="all"?"Full expeditions":"Up to "+scope+" floors";
  document.querySelector("h1").textContent=title;
  document.title="Roughshod | "+title;
}
const win=r=>r.outcome==="Floor completed"||r.outcome==="Expedition completed";
const death=r=>r.outcome==="Defeated";
const blocked=r=>["Route stalled","No open route","Exit blocked"].includes(r.outcome);
const late=r=>r.outcome==="Time limit";
const issue=r=>!win(r)&&!death(r);
const changed=p=>!p.start||!p.start.layout||!p.start.population||!p.start.player;
function row(id,values){
  const tr=el(id).insertRow();
  for(const item of values){
    const td=tr.insertCell();
    if(item instanceof Node)td.append(item);
    else td.textContent=item;
  }
  return tr;
}
function link(text,path){
  const a=document.createElement("a");
  a.href=path;a.textContent=text;return a;
}
function paragraph(text,style=""){
  const p=document.createElement("div");
  p.textContent=text;p.className=style;el("note").append(p);
}
const signed=n=>(n>0?"+":"")+n.toFixed(1);
el("subtitle").textContent=[pairs.length+" pairs",m.config.worlds.length+" worlds",
    m.config.behavior_seeds.length+" behavior seed(s)",m.config.risk+" risk",m.workers+" worker(s)"].join("   /   ");
if(strategy){
  el("strategy").hidden=el("split").hidden=false;
  el("filter").add(new Option("Different upgrade","split"));
  el("filter").add(new Option("Reached a choice","menu"));
  paragraph("A takes the first offer. B scores both offers. Both use the same game preset and shopping rules.");
  paragraph(sum(pairs,p=>!!p.matched_until_choice)+" of "+pairs.length+" pairs matched through the first different decision or the entire run.");
}
else if(m.control)paragraph("Identical presets. "+pairs.filter(p=>p.identical).length+" of "+pairs.length+" trace pairs matched.");
else if(m.changes.length)for(const text of m.changes)paragraph(text);
else paragraph("No reported setting differences.");
const failed=pairs.filter(p=>p.failed).length;
const different=pairs.filter(changed).length;
const hp=pairs.filter(p=>p.start?.initial_hp_equal===false).length;
if(failed)paragraph(failed+" failed pairs. Treat this comparison as incomplete.","bad");
if(different)paragraph(different+" pairs have different or missing layouts, populations or player starts. Check them before interpreting the result.","warn");
else paragraph("All starting layouts, populations and player starts matched.","good");
paragraph("Starting enemy HP differed in "+hp+" pairs.","hint");
const rolling=p=>win(p.B)-win(p.A);
// Resample worlds, keeping all behavior repeats of the same world together.
function interval(sample){
  const groups=new Map();
  for(const p of sample)groups.set(p.world,(groups.get(p.world)||0)+rolling(p));
  const values=Array.from(groups.values());
  if(values.length<2||sample.some(p=>p.failed))return "Unavailable";
  let state=0x5b941ad7;
  const samples=[];
  for(let i=0;i<2000;i++){
    let total=0;
    for(let j=0;j<values.length;j++){
      state=(Math.imul(state,1664525)+1013904223)>>>0;
      total+=values[Math.floor(state/4294967296*values.length)];
    }
    samples.push(100*total/sample.length);
  }
  samples.sort((a,b)=>a-b);
  return signed(samples[49])+" to "+signed(samples[1949]);
}
el("uncertainty").textContent="Exploratory 95% bootstrap intervals use 2,000 resamples of whole worlds. Repeats stay together. The denominator includes every planned start. A small or uniform sample can give a misleadingly narrow interval.";
for(const name of names){
  el("who").add(new Option(name,name));
  const s=pairs.filter(p=>p.player===name),n=s.length;
  if(strategy){
    const valid=s.filter(p=>p.matched_until_choice),split=valid.filter(p=>p.split_tick);
    const delta=(key,scale=1)=>split.length?signed(sum(split,p=>p.B[key]-p.A[key])/split.length/scale):"—";
    row("choices",[name,valid.length,sum(valid,p=>p.A.menus>0),split.length,
        sum(split,p=>win(p.A)),sum(split,p=>win(p.B)),delta("lost"),delta("combat",60)]);
  }
  const a=sum(s,p=>win(p.A)),b=sum(s,p=>win(p.B));
  const rate=count=>count+" / "+n+"  ("+(100*count/n).toFixed(0)+"%)";
  const delta=b-a;
  const tr=row("wins",[name,n,rate(a),rate(b),signed(100*delta/n),interval(s),
       sum(s,p=>rolling(p)>0),sum(s,p=>rolling(p)<0)]);
  if(delta)tr.cells[4].className=delta>0?"good":"bad";
  for(const side of ["A","B"]){
    const attempts=s.map(p=>p[side]);
    const measured=attempts.filter(r=>!r.error);
    const count=f=>sum(measured,f);
    const avg=(key,scale=1)=>measured.length?(count(r=>r[key])/measured.length/scale).toFixed(1):"—";
    row("stops",[name,side,count(r=>r.boss),count(win),count(death),count(blocked),count(late),
        count(r=>issue(r)&&!blocked(r)&&!late(r)),n-measured.length]);
    row("costs",[name,side,measured.length,avg("lost"),avg("healed"),avg("combat",60),avg("ticks",60),
        avg("shots"),avg("dodges"),avg("spent"),avg("charges"),avg("crossings"),avg("active_uses"),avg("second_choices")]);
  }
}
function outcome(r){
  if(!r.trace)return r.outcome;
  const a=link(r.outcome,r.trace);
  if(death(r))a.className="bad";
  if(issue(r))a.className="warn";
  return a;
}
function refresh(){
  el("runs").replaceChildren();
  const seed=el("seed").value.trim(),who=el("who").value,filter=el("filter").value;
  pairs.forEach((p,i)=>{
    if(seed&&seed!==p.world||who&&who!==p.player)return;
    const {A,B}=p;
    const show={"":true,swing:rolling(p)!==0,loss:death(A)||death(B),issue:p.failed||issue(A)||issue(B),start:changed(p),
                split:!!p.split_tick,menu:A.menus>0||B.menus>0};
    if(!show[filter])return;
    const both=(k,d=1)=>[A,B].map(r=>r.error?"—":(r[k]/d).toFixed(d===1?0:1)).join(" / ");
    const start=changed(p)?"Check":p.start.initial_hp_equal?"Matched":"HP differs";
    row("runs",[link("#"+(i+1),"pair-"+(i+1)+"/result.json"),p.world,p.behavior,p.player,
        outcome(A),outcome(B),both("lost"),both("combat",60),p.failed?"Error":start,both("floors_completed"),both("end_floor"),both("end_room"),
        ...(strategy?[p.split_tick?"F"+p.split_floor+" Room "+p.split_room+" · tick "+p.split_tick:"—"]:[])]);
  });
  el("count").textContent=el("runs").rows.length+" / "+pairs.length+" pairs";
}
for(const id of ["who","seed","filter"])el(id).oninput=refresh;
refresh();
</script></html>
)HTML";
    html.close();
    std::filesystem::rename(root/"report.html.part",root/"report.html");
}
} // namespace dw::autoplay
