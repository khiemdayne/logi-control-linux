#include "hidpp.h"
#include <QCoreApplication>
#include <iostream>
#include <stdexcept>

static void check(bool ok,const char *message){if(!ok)throw std::runtime_error(message);}
static Hidpp::Exchange scripted(bool percentage=true,bool optionalFailure=false,bool legacy=false,bool badPing=false,bool badLength=false){
    return [=](quint8 slot,quint8 feature,quint8 function,const QByteArray &p){
        check(slot==2,"wrong slot");
        if(feature==0 && function==1){check(p.size()==3,"ping challenge missing");return QByteArray::fromHex("0405")+char(badPing?quint8(p[2])^0xff:quint8(p[2]));}
        if(feature==0 && function==0){
            check(p.size()==2,"bad feature query");const auto id=(quint8(p[0])<<8)|quint8(p[1]);
            int index=id==5?3:id==0x1004?(legacy?0:7):id==0x1000?8:id==0x2201?9:0;
            return QByteArray(1,char(index))+QByteArray(2,'\0');
        }
        const QByteArray name("Logitech Lift Vertical");
        if(feature==3 && function==0)return QByteArray(1,char(badLength?255:name.size()));
        if(feature==3 && function==1){check(p.size()==1,"name offset missing");return name.mid(quint8(p[0]),16).leftJustified(16,'\0');}
        if(optionalFailure)throw std::runtime_error("timeout");
        if(feature==7 && function==0)return QByteArray::fromHex(percentage?"0f0200":"0f0000");
        if(feature==7 && function==1)return QByteArray::fromHex("49040000");
        if(feature==8 && function==0)return QByteArray::fromHex("381800");
        if(feature==9 && function==1)return QByteArray::fromHex("000190e0640fa00000");
        if(feature==9 && function==2){check(p==QByteArray(1,'\0'),"incorrect sensor");return QByteArray::fromHex("00064003e8");}
        throw std::runtime_error("unexpected request (possibly a write)");
    };
}
int main(int argc,char **argv){
    QCoreApplication app(argc,argv);
    try {
        const auto descriptor=QByteArray::fromHex("0600ff8511750895139102");
        check(Hidpp::hasLongOutputReport(descriptor),"valid long report descriptor rejected");
        check(!Hidpp::hasLongOutputReport(descriptor.left(9)),"truncated descriptor accepted");
        check(!Hidpp::hasLongOutputReport(QByteArray::fromHex("05018511750895139102")),"non-vendor report accepted");
        check(!Hidpp::hasLongOutputReport(QByteArray::fromHex("0600ff8511750895129102")),"wrong report size accepted");
        check(Hidpp::hasLongOutputReport(QByteArray::fromHex("0600ff851175089513a48510b49102")),"global push/pop broken");
        const auto q=Hidpp::makeReport(2,9,2,QByteArray(1,'\0'),5);
        check(q.size()==20 && q.toHex().startsWith("11020925"),"request framing");
        check(Hidpp::matchReply(q,q)==1,"matching response");
        auto other=q;other[1]=3;check(Hidpp::matchReply(q,other)==0,"wrong slot accepted");
        other=q;other[3]=0x20;check(Hidpp::matchReply(q,other)==0,"notification accepted");
        other=q;other[3]=0x26;check(Hidpp::matchReply(q,other)==0,"wrong software ID accepted");
        check(Hidpp::matchReply(q,q.left(8))==0,"truncated report accepted");
        check(Hidpp::matchReply(q,QByteArray::fromHex("1002ff09250300"))==-1,"protocol error not matched");
        check(Hidpp::matchReply(q,QByteArray::fromHex("1002ff09260300"))==0,"unrelated error accepted");
        check(Hidpp::matchReply(q,QByteArray::fromHex("10020925000640"))==1,"short response rejected");
        bool rejected=false;try{Hidpp::makeReport(2,9,16,{},5);}catch(const std::exception &){rejected=true;}check(rejected,"invalid function accepted");
        rejected=false;try{Hidpp::makeReport(2,9,2,QByteArray(17,'x'),5);}catch(const std::exception &){rejected=true;}check(rejected,"oversize payload accepted");
        auto d=Hidpp::inspect(scripted(),2);
        check(d.name=="Logitech Lift Vertical" && d.isLift() && d.protocol=="4.5","device identification");
        const auto baseIdentity=scripted();
        auto withIdentity=[&](quint8 slot,quint8 feature,quint8 function,const QByteArray &p){
            if(feature==0 && function==0 && p==QByteArray::fromHex("0003"))return QByteArray::fromHex("0a0000");
            if(feature==10 && function==0)return QByteArray::fromHex("0112345678");
            return baseIdentity(slot,feature,function,p);
        };
        check(Hidpp::inspect(withIdentity,2).unitId=="12345678","unit ID parsing failed");
        bool mismatchRejected=false;
        try{Hidpp::writeDpi(withIdentity,2,1000,"87654321");}catch(const std::exception &e){mismatchRejected=QString::fromUtf8(e.what()).contains("identity changed");}
        check(mismatchRejected,"DPI write did not enforce device identity");
        check(d.batteryPercent==73 && d.dpi==1600 && d.dpiFeature==9,"telemetry parsing");
        d=Hidpp::inspect(scripted(false),2);check(d.batteryPercent==-1 && d.batteryLevel=="Tốt","coarse battery reporting");
        d=Hidpp::inspect(scripted(true,true),2);check(d.isLift() && d.batteryPercent==-1 && d.dpi==-1,"optional errors hid device");
        check(Hidpp::inspect(scripted(true,false,true),2).batteryPercent==56,"legacy battery");
        rejected=false;try{Hidpp::inspect(scripted(true,false,false,true),2);}catch(const std::exception &){rejected=true;}check(rejected,"stale ping accepted");
        rejected=false;try{Hidpp::inspect(scripted(true,false,false,false,true),2);}catch(const std::exception &){rejected=true;}check(rejected,"unbounded name accepted");
        check(Hidpp::parseDpiList(QByteArray::fromHex("000190e0640fa00000")).size()==37,"DPI range expansion");
        check(Hidpp::parseDpiList(QByteArray::fromHex("000190032006400000"))==QVector<int>({400,800,1600}),"discrete DPI list");
        for(const auto &invalid:{"000190e0000fa00000","000190e0640f9f0000","00019001900000","0101900000","000190e0640fa0"}){
            rejected=false;try{Hidpp::parseDpiList(QByteArray::fromHex(invalid));}catch(const std::exception &){rejected=true;}check(rejected,"malformed DPI list accepted");
        }
        int writes=0;int hardwareDpi=1600;bool mismatch=false;
        const auto base=scripted();
        auto writable=[&](quint8 slot,quint8 feature,quint8 function,const QByteArray &p){
            if(feature==9 && function==3){check(p==QByteArray::fromHex("0004b0"),"wrong DPI write encoding");++writes;if(!mismatch)hardwareDpi=1200;return QByteArray(3,'\0');}
            if(feature==9 && function==2){QByteArray r;r.append(char(0));r.append(char(hardwareDpi>>8));r.append(char(hardwareDpi));return r;}
            return base(slot,feature,function,p);
        };
        check(Hidpp::writeDpi(writable,2,1200)==1200 && writes==1,"verified DPI write");
        rejected=false;try{Hidpp::writeDpi(writable,2,1250);}catch(const std::exception &){rejected=true;}check(rejected && writes==1,"unsupported DPI was written");
        hardwareDpi=1600;mismatch=true;rejected=false;try{Hidpp::writeDpi(writable,2,1200);}catch(const std::exception &){rejected=true;}check(rejected && writes==2,"read-back mismatch accepted");
        auto lostReadBack=[&](quint8 slot,quint8 feature,quint8 function,const QByteArray &p){
            if(feature==9 && function==2 && writes>=3)return QByteArray();
            return writable(slot,feature,function,p);
        };
        rejected=false;try{Hidpp::writeDpi(lostReadBack,2,1200);}catch(const std::exception &){rejected=true;}check(rejected && writes==3,"missing read-back accepted");
        auto wrongMouse=[&](quint8 slot,quint8 feature,quint8 function,const QByteArray &p){
            if(feature==3 && function==0)return QByteArray(1,char(8));
            if(feature==3 && function==1)return QByteArray("MX Mouse");
            return writable(slot,feature,function,p);
        };
        rejected=false;try{Hidpp::writeDpi(wrongMouse,2,1200);}catch(const std::exception &){rejected=true;}check(rejected && writes==3,"non-Lift was written");
        d.name="Forklift";check(!d.isLift(),"false Lift match");
    }catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
    return 0;
}
