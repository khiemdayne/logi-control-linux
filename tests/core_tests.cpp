#include "profile.h"
#include "devices.h"
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QTemporaryDir>
#include <iostream>
int main(int argc,char **argv){
 QCoreApplication app(argc,argv);QTemporaryDir temp;if(!temp.isValid())return 1;
 auto check=[](bool ok,const char *message){if(!ok)std::cerr<<message<<"\n";return ok;};
 QString error;Profile p;p.dpi=1600;p.back="Volume down";const auto path=temp.path()+"/nested/profile.json";
 if(!check(p.save(path,error),"save failed"))return 1;
 Profile read;if(!check(Profile::load(path,read,error)&&read.dpi==1600&&read.back==p.back,"roundtrip failed"))return 1;
 QFile f(path);f.open(QIODevice::WriteOnly);f.write("{\"version\":1,\"dpi\":99999}");f.close();
 if(!check(!Profile::load(path,read,error)&&read.dpi==1600,"invalid load mutated profile"))return 1;
 p.dpi=0;if(!check(!p.save(path,error),"invalid profile accepted"))return 1;
 const auto root=temp.path()+"/hid";QDir().mkpath(root+"/hidraw0/device");QDir().mkpath(root+"/hidraw1/device");
 for(auto entry:{"hidraw0","hidraw1"}){QFile u(root+"/"+entry+"/device/uevent");u.open(QIODevice::WriteOnly);u.write("HID_ID=0003:0000046D:0000C548\nHID_NAME=Logitech USB Receiver\n");}
 if(!check(scanLogitech(root).size()==1,"receiver interfaces not deduplicated"))return 1;
 if(!check(scanLogitech(temp.path()+"/absent").isEmpty(),"absent sysfs failed"))return 1;
 return 0;
}
