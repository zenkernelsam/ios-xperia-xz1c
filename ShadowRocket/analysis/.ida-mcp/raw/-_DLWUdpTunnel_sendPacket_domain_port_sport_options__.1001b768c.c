// -[DLWUdpTunnel sendPacket:domain:port:sport:options:] @ 0x1001b768c size=0x130
void __cdecl -[DLWUdpTunnel sendPacket:domain:port:sport:options:](
        DLWUdpTunnel *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5,
        unsigned __int16 a6,
        unsigned int a7)
{
  id v12; // x24
  id v13; // x22
  DLWDNSTunnel *v14; // x25
  OS_dispatch_queue *v15; // x26
  id v16; // x20
  id v17; // x21
  _QWORD v18[5]; // [xsp+0h] [xbp-80h] BYREF
  id v19; // [xsp+28h] [xbp-58h]
  id v20; // [xsp+30h] [xbp-50h]
  unsigned __int16 v21; // [xsp+38h] [xbp-48h]
  unsigned __int16 v22; // [xsp+3Ah] [xbp-46h]

  v12 = objc_retain(a3);
  v13 = objc_retain(a4);
  v14 = objc_retainAutoreleasedReturnValue(+[DLWDNSTunnel sharedInstance](&OBJC_CLASS___DLWDNSTunnel, "sharedInstance"));
  v15 = objc_retainAutoreleasedReturnValue(-[DLWUdpTunnel queue](self, "queue"));
  v18[0] = _NSConcreteStackBlock;
  v18[1] = 3254779904LL;
  v18[2] = sub_1001B77BC;
  v18[3] = &unk_10071D8F8;
  v18[4] = self;
  v19 = v13;
  v20 = v12;
  v21 = a5;
  v22 = a6;
  v16 = objc_retain(v12);
  v17 = objc_retain(v13);
  -[DLWDNSTunnel lookup:options:queue:block:](v14, "lookup:options:queue:block:", v17, a7, v15, v18);
  objc_release(v15);
  objc_release(v14);
  objc_release(v20);
  objc_release(v19);
  objc_release(v16);
  objc_release(v17);
}