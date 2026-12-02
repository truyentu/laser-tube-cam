#include "ViewTools.h"
#include "DocumentController.h"
#include <core/result_scene.h>
#include <geometry/api/GeometryFactory.h>
#include <geometry/api/ISurfaceMapper.h>
#include <QCheckBox>
#include <QGroupBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <algorithm>
#include <cmath>
#ifdef LTC_HAS_OCCT
#include <geometry/occt/OcctSectionWires.h>
#include <BRepAdaptor_Curve.hxx>
#include <BRepTools_WireExplorer.hxx>
#endif

namespace ltc {
namespace {
bool finite(const Vec3& p){return std::isfinite(p.x)&&std::isfinite(p.y)&&std::isfinite(p.z);}
void face(ViewContour& c,const TubeProfile& p) {
    if(p.isRound()||c.boundary.points.size()<2)return;
    // Same YZ face convention as OcctSurfaceMapper, no face for round cutoffs.
    for(const auto& candidate: {std::pair{"up",1}, {"bottom",-1},{"right",2},{"left",-2}}) {
        const double plane=std::abs(candidate.second)==1?p.height/2:p.width/2;
        if(std::all_of(c.boundary.points.begin(),c.boundary.points.end(),[&](const Vec3& v){
            const double value=std::abs(candidate.second)==1?v.y:v.z;
            return std::abs(value-(candidate.second>0?plane:-plane))<1e-5;
        })){c.planar=true;c.face=candidate.first;return;}
    }
}
}
ViewInventory inspectView(const DocumentController& controller,const std::set<std::string>& selected) {
    ViewInventory out;const auto w=controller.layerWorkspace();
    out.token=layerToken(controller.layerProject(),w);
    if(w.busy){out.unavailable="Workspace is busy - wait until stopped";return out;}
    const auto& doc=controller.doc();const auto& parts=controller.layerProject().parts;
    std::set<std::string> keys;std::size_t count=0;
    const auto append=[&](ViewContour c,const TubeProfile& profile) {
        if(c.boundary.points.size()<2||c.boundary.points.size()>1000000-count||
           !keys.insert(c.key).second||!std::all_of(c.boundary.points.begin(),c.boundary.points.end(),finite))
            throw LayerError("Contour geometry is unavailable or ambiguous");
        count+=c.boundary.points.size();face(c,profile);out.contours.push_back(std::move(c));
    };
    try {
        if(w.resultContext) {
            std::string reason;const auto scene=buildResultScene(doc,w.resultId,&reason);
            if(!scene)throw LayerError(reason);
            const auto result=std::find_if(controller.layerProject().results.begin(), controller.layerProject().results.end(),
                [&](const auto& item){return item.id==w.resultId;});
            if(result==controller.layerProject().results.end())throw LayerError("Result identity unavailable");
            std::set<std::string> pseudoKeys;
            std::string mergeError;
            if(!validateMergeGroups(controller.layerProject(),*result,&mergeError))throw LayerError(mergeError);
            for(const auto& group:result->mergeGroups)
                for(const auto& ref:group.internalCutoffs)pseudoKeys.insert(ref.placementId+"/"+ref.contour.localId);
            out.profile=scene->profile;
            for(const auto& placement:scene->placements) {
                const auto p=std::find_if(parts.begin(),parts.end(),[&](const auto& p){return p.id==placement.partId;});
                if(p==parts.end())throw LayerError("Placement source identity unavailable");
                for(const auto& contour:placement.contours) {
                    const auto local=contour.id.substr(placement.id.size()+1);
                    const auto binding=std::find_if(p->contours.begin(),p->contours.end(),[&](const auto& b){return b.localId==local;});
                    if(binding==p->contours.end())throw LayerError("Placement binding unavailable");
                    ViewContour c;c.key=contour.id;c.source={p->id,p->epoch,local};
                    c.kind=binding->kind;c.layer=binding->layerId;c.pseudo=pseudoKeys.contains(contour.id);c.boundary=contour.boundary;
                    auto worldProfile=placement.profile;
                    const auto quarter=std::round(placement.rotationDeg/90.);
                    // Axis-aligned quarter turns retain named world faces.
                    // Other angles have no face parallel to those world planes.
                    if(std::abs(placement.rotationDeg-quarter*90.)>1e-7)worldProfile=TubeProfile{};
                    else if(static_cast<int>(quarter)%2)std::swap(worldProfile.width,worldProfile.height);
                    append(c,worldProfile);
                }
            }
            for(const auto& key:selected)if(keys.contains(key))out.selected.insert(key);
        } else {
            const auto p=std::find_if(parts.begin(),parts.end(),[&](const auto& p){return p.id==w.partId;});
            if(p==parts.end())throw LayerError("Choose a source part");
            out.profile=doc.profile;out.seamAngleDeg=doc.seamAngle;
            for(const auto& b:p->contours) {
                const auto f=std::find_if(doc.features.features.begin(),doc.features.features.end(),[&](const auto& f){return std::to_string(f.id)==b.localId;});
                if(f==doc.features.features.end())throw LayerError("Source geometry unavailable");
                if(!f->enabled)continue;
                ViewContour c;c.key=b.localId;c.source={p->id,p->epoch,b.localId};c.featureId=f->id;
                c.kind=b.kind;c.layer=b.layerId;c.boundary=f->boundary3D;append(c,doc.profile);
                if(controller.isFeatureSelected(f->id))out.selected.insert(c.key);
            }
        }
    } catch(const std::exception& error){out.profile.reset();out.contours.clear();out.selected.clear();out.unavailable=QString::fromUtf8(error.what());}
    if(out.contours.empty()&&out.unavailable.isEmpty())out.unavailable="No available contours in this context";
    return out;
}
namespace {
struct PolylineParam {
    double length=0;
    bool closed=false;
    std::vector<Vec3> pts;
    std::vector<double> cum;
    Vec3 eval(double uNorm) const {
        if(pts.empty()||length<=0)return {};
        double d=0;
        if(closed) {
            double f=std::fmod(uNorm,1.);if(f<0)f+=1.;
            d=f*length;
        } else {
            d=std::clamp(uNorm,0.,1.)*length;
        }
        auto it=std::lower_bound(cum.begin(),cum.end(),d);
        if(it==cum.begin())return pts.front();
        if(it==cum.end())return pts.back();
        const std::size_t idx=static_cast<std::size_t>(std::distance(cum.begin(),it));
        const double span=cum[idx]-cum[idx-1];
        const double t=span>1e-12?(d-cum[idx-1])/span:0.;
        return pts[idx-1]+(pts[idx]-pts[idx-1])*t;
    }
};
PolylineParam buildPolylineParam(const EdgeChain3D& boundary) {
    PolylineParam out;out.closed=boundary.isClosed;
    if(boundary.points.size()<2)return out;
    out.pts=boundary.points;
    if(boundary.isClosed&&(out.pts.back()-out.pts.front()).length()>1e-9)out.pts.push_back(out.pts.front());
    out.cum.push_back(0.);
    for(std::size_t i=1;i<out.pts.size();++i) {
        if(!finite(out.pts[i-1])||!finite(out.pts[i]))throw LayerError("Nonfinite contour geometry");
        const auto d=out.pts[i]-out.pts[i-1];out.length+=std::hypot(d.x,d.y,d.z);
        if(!std::isfinite(out.length))throw LayerError("Contour length overflow");
        out.cum.push_back(out.length);
    }
    if(out.length<1e-7){out.pts.clear();out.cum.clear();out.length=0;}
    return out;
}
std::vector<Vec3> sampleAtPhase(const PolylineParam& poly,int count,double phase,int direction) {
    std::vector<Vec3> samples;samples.reserve(static_cast<std::size_t>(count));
    for(int i=0;i<count;++i) {
        const double step=poly.closed?(static_cast<double>(i)/count):(static_cast<double>(i)/(count-1));
        const double u=poly.closed?(phase+direction*step):(direction==1?step:(1.-step));
        samples.push_back(poly.eval(u));
    }
    return samples;
}
Vec3 centroidOf(const std::vector<Vec3>& pts) {
    Vec3 c{0,0,0};if(pts.empty())return c;
    for(const auto& p:pts)c=c+p;
    return c/static_cast<double>(pts.size());
}
bool verifyPairwiseChords(const std::vector<double>& ad,const std::vector<Vec3>& bp,double tolShape) {
    const int count=static_cast<int>(bp.size());
    for(int i=0;i<count;++i) {
        for(int j=i+1;j<count;++j) {
            const auto d=bp[i]-bp[j];
            const double bij=std::hypot(d.x,d.y,d.z);
            if(std::abs(ad[i*count+j]-bij)>tolShape)return false;
        }
    }
    return true;
}
bool congruent(const PolylineParam& a,const PolylineParam& b) {
    if(a.pts.empty()||b.pts.empty()||a.closed!=b.closed)return false;
    const double maxLen=std::max(a.length,b.length);
    const double tolLen=std::max(0.06,2.5e-3*maxLen);
    if(std::abs(a.length-b.length)>tolLen)return false;

    const double tolShape=std::max(0.08,4.0e-3*maxLen);
    constexpr int count=64;
    const auto ap=sampleAtPhase(a,count,0.,1);
    const Vec3 ac=centroidOf(ap);
    std::vector<double> ar(count),ad(count*count);
    for(int i=0;i<count;++i) {
        const auto d=ap[i]-ac;ar[i]=std::hypot(d.x,d.y,d.z);
        for(int j=0;j<count;++j){const auto cij=ap[i]-ap[j];ad[i*count+j]=std::hypot(cij.x,cij.y,cij.z);}
    }

    if(!a.closed) {
        for(const int dir:{1,-1}) {
            const auto bp=sampleAtPhase(b,count,0.,dir);
            if(verifyPairwiseChords(ad,bp,tolShape))return true;
        }
        return false;
    }

    const auto phaseCost=[&](double phase,int dir) {
        const auto bp=sampleAtPhase(b,count,phase,dir);
        const Vec3 bc=centroidOf(bp);
        double errSq=0;
        for(int i=0;i<count;++i) {
            const auto dc=bp[i]-bc;
            const double dr=std::hypot(dc.x,dc.y,dc.z)-ar[i];
            const int j=(i+8)%count,k=(i+24)%count;
            const auto dj=bp[i]-bp[j],dk=bp[i]-bp[k];
            const double e1=std::hypot(dj.x,dj.y,dj.z)-ad[i*count+j];
            const double e2=std::hypot(dk.x,dk.y,dk.z)-ad[i*count+k];
            errSq+=dr*dr+e1*e1+e2*e2;
        }
        return errSq;
    };

    // Continuous arc-length phase alignment handles arbitrary 3D OCCT start vertices across opposite tube faces
    constexpr int coarseSteps=128;
    for(const int dir:{1,-1}) {
        std::array<std::pair<double,double>,4> bestCand;
        bestCand.fill({std::numeric_limits<double>::infinity(),0.});
        for(int s=0;s<coarseSteps;++s) {
            const double ph=static_cast<double>(s)/coarseSteps;
            const double cost=phaseCost(ph,dir);
            for(std::size_t slot=0;slot<bestCand.size();++slot) {
                if(cost<bestCand[slot].first) {
                    for(std::size_t m=bestCand.size()-1;m>slot;--m)bestCand[m]=bestCand[m-1];
                    bestCand[slot]={cost,ph};
                    break;
                }
            }
        }
        for(const auto& [initCost,initPh]:bestCand) {
            if(!std::isfinite(initCost))continue;
            double ph=initPh,step=0.5/coarseSteps,best=initCost;
            for(int iter=0;iter<14;++iter) {
                const double cMinus=phaseCost(ph-step,dir);
                const double cPlus=phaseCost(ph+step,dir);
                if(cMinus<best&&cMinus<=cPlus){best=cMinus;ph-=step;}
                else if(cPlus<best){best=cPlus;ph+=step;}
                else step*=0.5;
            }
            const auto bp=sampleAtPhase(b,count,ph,dir);
            if(verifyPairwiseChords(ad,bp,tolShape))return true;
        }
    }
    return false;
}
}
std::set<std::string> querySimilarViewSelection(const ViewInventory& inventory) {
    if(!inventory.available()||inventory.selected.size()!=1)throw LayerError("Select exactly one current contour");
    const auto seed=std::find_if(inventory.contours.begin(),inventory.contours.end(),[&](const auto& c){return inventory.selected.contains(c.key);});
    if(seed==inventory.contours.end())throw LayerError("Selected contour is unavailable");
    std::size_t count=0;std::set<std::string> keys;
    for(const auto& c:inventory.contours) {
        if(c.boundary.points.size()>1000000-count||!keys.insert(c.key).second)throw LayerError("Contour geometry is unavailable or ambiguous");
        count+=c.boundary.points.size();
    }
    const auto shape=buildPolylineParam(seed->boundary);if(shape.pts.empty())throw LayerError("Selected contour is degenerate");
    std::set<std::string> result;
    for(const auto& c:inventory.contours)if(c.kind==seed->kind&&c.pseudo==seed->pseudo&&c.layer==seed->layer&&c.boundary.isClosed==seed->boundary.isClosed&&
        congruent(shape,buildPolylineParam(c.boundary)))result.insert(c.key);
    return result;
}
EdgeChain3D viewSectionBoundary(const ViewInventory& inventory) {
    EdgeChain3D out;
    if(!inventory.available()||!inventory.profile||stockSectionKey(*inventory.profile).empty()||
       !std::isfinite(inventory.seamAngleDeg)||std::abs(inventory.seamAngleDeg)>360)return out;
    const auto& p=*inventory.profile;const auto perimeter=p.perimeter();
    if(!std::isfinite(p.length)||p.length<=0||!std::isfinite(perimeter)||perimeter<=0)return out;
    auto mapper=GeometryFactory::createSurfaceMapper();if(!mapper)return out;
    mapper->setTubeProfile(p);mapper->setSeamAngle(inventory.seamAngleDeg);
    // A display standoff reveals the real section without clipping/editing CAD.
    const double x=-std::min(5.,p.length*.025);
    if(p.isOpenProfile()) {
#ifdef LTC_HAS_OCCT
        // Section display is the closed material boundary, not a periodic
        // walk over the disconnected/open CAM mold faces.
        try {
            const auto wire=occtOpenSectionWire(p,x);
            for(BRepTools_WireExplorer edges(wire);edges.More();edges.Next()) {
                const auto edge=edges.Current();BRepAdaptor_Curve curve(edge);
                const double first=curve.FirstParameter(),last=curve.LastParameter();
                const double length=curve.GetType()==GeomAbs_Circle?
                    curve.Circle().Radius()*std::abs(last-first):curve.Value(first).Distance(curve.Value(last));
                const int count=std::clamp(static_cast<int>(std::ceil(length/.25)),1,4096);
                for(int i=0;i<count;++i) {
                    const double t=static_cast<double>(i)/count;
                    const auto v=curve.Value(edge.Orientation()==TopAbs_REVERSED?last-(last-first)*t:first+(last-first)*t);
                    out.points.push_back({v.X(),v.Y(),v.Z()});
                }
            }
            out.isClosed=out.points.size()>2;
        } catch(const std::exception& error) {qWarning("Open section display: %s",error.what());return {};}
#endif
        return out;
    }
    std::vector<double> lengths;
    if(p.isRound())lengths={perimeter};
    else for(int side=0;side<4;++side) {
        lengths.push_back((side%2==0?p.width:p.height)-2*p.cornerRadius);
        if(p.cornerRadius>0)lengths.push_back(M_PI*p.cornerRadius/2);
    }
    double start=0;
    for(const auto length:lengths) {
        const int samples=std::clamp(static_cast<int>(std::min(4096.,std::ceil(length/.5))),p.isRound()?64:1,p.isRound()?4096:256);
        for(int i=0;i<samples;++i) {
            auto point=mapper->to3D({x,start+length*i/samples});
            if(!finite(point))return {};
            if(out.points.empty()||(point-out.points.back()).length()>1e-7)out.points.push_back(point);
        }
        start+=length;
    }
    out.isClosed=out.points.size()>2;return out;
}
std::set<std::string> queryViewSelection(const ViewInventory& inventory,const ViewFilter& f) {
    if(!std::isfinite(f.minMm)||!std::isfinite(f.maxMm)||f.minMm<0||f.maxMm<f.minMm)
        throw LayerError("Enter finite values: 0 <= min <= max mm");
    if(!inventory.unavailable.isEmpty())throw LayerError(inventory.unavailable.toStdString());
    std::set<std::string> out=f.keep?inventory.selected:std::set<std::string>{};
    for(const auto& c:inventory.contours) {
        const bool typeAny=f.types.empty()&&!f.pseudo;
        const bool typeMatch=typeAny||(f.pseudo&&c.pseudo)||(!c.pseudo&&!f.types.empty()&&f.types.contains(c.kind));
        if(!typeMatch)continue;
        if(!f.layers.empty()&&!f.layers.contains(c.layer))continue;
        if(!f.face.empty()&&(!c.planar||c.face!=f.face))continue;
        if(c.boundary.points.size()<2||!std::all_of(c.boundary.points.begin(),c.boundary.points.end(),finite))throw LayerError("Nonfinite contour geometry");
        double length=c.boundary.totalLength();
        if(c.boundary.isClosed)length+=(c.boundary.points.back()-c.boundary.points.front()).length();
        if(!std::isfinite(length))throw LayerError("Contour length overflow");
        if(f.range==ViewRange::Smaller&&!(length<f.minMm))continue;
        if(f.range==ViewRange::Larger&&!(length>f.maxMm))continue;
        if(f.range==ViewRange::Between&&!(length>=f.minMm&&length<=f.maxMm))continue;
        out.insert(c.key);
    }
    return out;
}
bool applyPartViewSelection(DocumentController& c,const ViewInventory& inventory,const std::set<std::string>& keys,QString* error) {
    std::set<int> ids;
    for(const auto& key:keys) {
        const auto found=std::find_if(inventory.contours.begin(),inventory.contours.end(),[&](const auto& v){return v.key==key;});
        if(found==inventory.contours.end()||found->featureId<0){if(error)*error="Invalid contour selection";return false;}
        ids.insert(found->featureId);
    }
    return c.replaceFeatureSelection(inventory.token,ids,error);
}
std::optional<ViewMeasurement> measureViewPoints(const Vec3& start,const Vec3& end) {
    if(!finite(start)||!finite(end))return std::nullopt;
    const auto delta=end-start;if(!finite(delta))return std::nullopt;
    const double distance=std::hypot(delta.x,delta.y,delta.z);
    if(!std::isfinite(distance))return std::nullopt;
    return ViewMeasurement{start,end,delta,distance};
}
QString formatViewMeasurement(const ViewMeasurement& m) {
    const auto point=[](const Vec3& p){return QString("(%1, %2, %3)").arg(p.x,0,'f',4).arg(p.y,0,'f',4).arg(p.z,0,'f',4);};
    return QString("Starting point: %1\nEnd point: %2\nInterval: %3 mm\nΔX: %4; ΔY: %5; ΔZ: %6 mm")
        .arg(point(m.start),point(m.end)).arg(m.distance,0,'f',4)
        .arg(m.delta.x,0,'f',4).arg(m.delta.y,0,'f',4).arg(m.delta.z,0,'f',4);
}

AdvancedSelectionDialog::AdvancedSelectionDialog(Read read,Commit commit,const std::array<ProjectLayer,8>& layers,QWidget* owner):QDialog(owner) {
    const auto initial=read();setObjectName("viewAdvancedDialog");setWindowTitle("Advanced");
    setWindowFlag(Qt::FramelessWindowHint);setModal(true);setFixedSize(312,635);
    setStyleSheet("QDialog{background:#efefef;border:1px solid #9aadb9;} QGroupBox{border:1px solid #ccc;margin-top:8px;} QGroupBox::title{subcontrol-origin:margin;left:12px;} QCheckBox,QRadioButton,QLabel{border:0;} QLineEdit{background:white;border:1px solid #aaa;} QPushButton{background:#efefef;border:1px solid #888;}");
    const auto label=[&](const QString& text,QRect rect){auto* l=new QLabel(text,this);l->setGeometry(rect);return l;};
    label("Advanced",{10,0,255,29});auto* close=new QPushButton(QString::fromUtf8("×"),this);close->setGeometry(275,0,35,29);connect(close,&QPushButton::clicked,this,&QDialog::reject);
    label("Advanced",{3,31,300,19});label("Select graphics meeting multi conditions",{3,51,306,18});
    label("Types OR · Layers OR · groups AND. Empty = any.",{8,78,300,22});
    auto* type=new QGroupBox("Type",this);type->setGeometry(2,104,308,117);
    QList<QCheckBox*> types;const QStringList names{"Cutoff line","Pseudo cutting","Surface hole"};
    for(int i=0;i<3;++i){auto* c=new QCheckBox(names[i],type);c->setObjectName(QString("type-%1").arg(i));c->setGeometry(12,20+i*24,285,22);types<<c;}
    types[1]->setToolTip("Result-owned qualified internal cutoff");
    auto* layer=new QGroupBox("Layer",this);layer->setGeometry(2,225,308,124);QList<QCheckBox*> checks;
    for(int i=0;i<8;++i){auto* c=new QCheckBox(layer);c->setObjectName(QString("filter-layer-%1").arg(i+1));c->setGeometry(12+(i%3)*85,23+(i/3)*24,72,21);c->setToolTip(QString::fromStdString(layers[i].name));
        auto* color=new QLabel(c);color->setGeometry(18,3,22,15);color->setStyleSheet("background:"+QString::fromStdString(layers[i].color));checks<<c;}
    auto* range=new QGroupBox("Size range · contour length (target)",this);range->setGeometry(2,352,308,164);
    QList<QRadioButton*> ranges;const QStringList modes{"Smaller than min contour","Larger than max contour","Between min and max contour","All size"};
    for(int i=0;i<4;++i){auto* r=new QRadioButton(modes[i],range);r->setObjectName(QString("range-%1").arg(i));r->setGeometry(12,20+i*22,280,22);ranges<<r;}ranges[0]->setChecked(true);
    auto* minimum=new QLineEdit("1",range);minimum->setObjectName("filter-min");minimum->setGeometry(113,113,80,21);
    auto* maximum=new QLineEdit("100",range);maximum->setObjectName("filter-max");maximum->setGeometry(113,137,80,21);
    auto* minLabel=new QLabel("Min contour value",range);minLabel->setGeometry(12,113,100,21);
    auto* maxLabel=new QLabel("Max contour value",range);maxLabel->setGeometry(12,137,100,21);
    for(int y:{113,137}){auto* unit=new QLabel("mm",range);unit->setGeometry(198,y,40,21);}
    auto* other=new QGroupBox("Other",this);other->setGeometry(2,520,308,76);
    auto* keep=new QRadioButton("Keep last selected result",other);keep->setObjectName("filter-keep");keep->setGeometry(12,17,280,21);
    auto* clear=new QRadioButton("Clear last selected result",other);clear->setObjectName("filter-clear");clear->setGeometry(12,41,280,21);clear->setChecked(true);
    auto* preview=label("",{16,199,280,18});preview->setObjectName("advanced-preview");
    auto* error=label("",{6,584,300,16});error->setObjectName("advanced-error");error->setWordWrap(true);error->setStyleSheet("color:#ad2222;background:#efefef;");error->hide();
    auto* confirm=new QPushButton("Confirm",this);confirm->setObjectName("advanced-confirm");confirm->setGeometry(135,601,84,30);
    auto* cancel=new QPushButton("Cancel",this);cancel->setObjectName("advanced-cancel");cancel->setGeometry(223,601,84,30);
    connect(cancel,&QPushButton::clicked,this,&QDialog::reject);
    const auto filter=[=] {
        ViewFilter f;bool a=false,b=false;f.minMm=minimum->text().toDouble(&a);f.maxMm=maximum->text().toDouble(&b);
        if(!a||!b)throw LayerError("Enter finite values: 0 <= min <= max mm");
        if(types[0]->isChecked())f.types.insert(ContourKind::Cutoff);if(types[1]->isChecked())f.pseudo=true;if(types[2]->isChecked())f.types.insert(ContourKind::Hole);
        for(int i=0;i<8;++i)if(checks[i]->isChecked())f.layers.insert(layers[i].id);
        f.range=ranges[0]->isChecked()?ViewRange::Smaller:ranges[1]->isChecked()?ViewRange::Larger:ranges[2]->isChecked()?ViewRange::Between:ViewRange::All;
        f.keep=keep->isChecked();return f;
    };
    const auto updatePreview=[=] {
        try {
            auto f=filter();const auto selected=queryViewSelection(initial,f);f.keep=false;
            preview->setText(QString("Matched: %1 · Selected: %2").arg(queryViewSelection(initial,f).size()).arg(selected.size()));
        }catch(const std::exception&){preview->setText("Invalid range - selection unchanged");}
    };
    for(auto* c:types)connect(c,&QCheckBox::toggled,this,updatePreview);
    for(auto* c:checks)connect(c,&QCheckBox::toggled,this,updatePreview);
    for(auto* r:ranges)connect(r,&QRadioButton::toggled,this,updatePreview);
    for(auto* r:{keep,clear})connect(r,&QRadioButton::toggled,this,updatePreview);
    for(auto* e:{minimum,maximum})connect(e,&QLineEdit::textChanged,this,updatePreview);
    updatePreview();
    connect(confirm,&QPushButton::clicked,this,[=,this]{try {
        const auto current=read();if(current.token!=initial.token||current.selected!=initial.selected)throw LayerError("Context changed - cancel and reopen Advanced");
        QString message;const auto keys=queryViewSelection(initial,filter());
        if(!commit(initial,keys,&message))throw LayerError(message.toStdString());accept();
    }catch(const std::exception& e){error->setText(QString::fromUtf8(e.what()));error->show();error->raise();}});
    if(owner)move(owner->mapToGlobal(QPoint((owner->width()-width())/2,(owner->height()-height())/2)));
}
}
