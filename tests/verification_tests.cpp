#include "hidpp.h"
#include "button_actions.h"
#include <QCoreApplication>
#include <linux/input-event-codes.h>
#include <iostream>
#include <stdexcept>
static void check(bool ok,const char *why){if(!ok)throw std::runtime_error(why);}
int main(int argc,char **argv){
    QCoreApplication app(argc,argv);
    try {
        int flags=0,writes=0;bool loseFirstAck=false,restoreFails=false;
        Hidpp::Exchange exchange=[&](quint8 slot,quint8 feature,quint8 fn,const QByteArray &payload){
            check(slot==2 && feature==9 && payload.left(2)==QByteArray::fromHex("0053"),"unexpected test target");
            if(fn==3){
                ++writes;const int requested=quint8(payload[2]);
                check((requested&0x0c)==0 && payload.mid(3)==QByteArray(2,'\0'),"test modified persistent flags or native mapping");
                if(restoreFails && !(requested&1))throw std::runtime_error("restore failed");
                if(requested&2)flags=(flags&~1)|(requested&1);
                if(requested&0x20)flags=(flags&~0x10)|(requested&0x10);
                if(loseFirstAck && writes==1)throw std::runtime_error("lost ACK after write");
                return payload;
            }
            check(fn==2 && payload.size()==2,"unexpected request");return payload+QByteArray(1,char(flags))+QByteArray(2,'\0');
        };
        auto report=Hidpp::verifyControlProtocol(exchange,2,9,0x53);
        check(report.value("success").toBool() && flags==0 && writes==4,"protocol verification failed or left diversion active");
        writes=0;flags=1;report=Hidpp::verifyControlProtocol(exchange,2,9,0x53);check(!report.value("success").toBool() && writes==0 && flags==1,"existing session was changed");
        flags=0;writes=0;loseFirstAck=true;report=Hidpp::verifyControlProtocol(exchange,2,9,0x53);
        check(!report.value("success").toBool() && flags==0 && writes==2 && report.value("restoreError").toString().isEmpty(),"lost write ACK not rolled back");
        writes=0;restoreFails=true;report=Hidpp::verifyControlProtocol(exchange,2,9,0x53);check(!report.value("success").toBool() && !report.value("restoreError").toString().isEmpty(),"restoration failure hidden");
        Profile defaults;const auto mapping=Buttons::mappings(defaults,true);
        check(mapping.size()==3 && mapping.value(0x53)==QVector<int>{BTN_SIDE},"diagnostics did not include native buttons");
    }catch(const std::exception &e){std::cerr<<e.what()<<'\n';return 1;}
    return 0;
}
