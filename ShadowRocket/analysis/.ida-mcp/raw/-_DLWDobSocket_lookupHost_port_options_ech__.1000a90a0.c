// -[DLWDobSocket lookupHost:port:options:ech:] @ 0x1000a90a0 size=0x138
void __cdecl -[DLWDobSocket lookupHost:port:options:ech:](
        DLWDobSocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        unsigned int a5,
        id a6)
{
  id v10; // x19
  id v11; // x20
  DLWDNSTunnel *v12; // x23
  OS_dispatch_queue *v13; // x24
  _QWORD v14[4]; // [xsp+8h] [xbp-78h] BYREF
  id v15; // [xsp+28h] [xbp-58h] BYREF
  unsigned int v16; // [xsp+30h] [xbp-50h]
  unsigned __int16 v17; // [xsp+34h] [xbp-4Ch]
  id location; // [xsp+38h] [xbp-48h] BYREF

  v10 = objc_retain(a3);
  v11 = objc_retain(a6);
  objc_initWeak(&location, self);
  -[DLWDobSocket setResolving:](self, "setResolving:", 1);
  v12 = objc_retainAutoreleasedReturnValue(+[DLWDNSTunnel sharedInstance](&OBJC_CLASS___DLWDNSTunnel, "sharedInstance"));
  v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
  v14[0] = _NSConcreteStackBlock;
  v14[1] = 3254779904LL;
  v14[2] = sub_1000A91FC;
  v14[3] = &unk_100719878;
  objc_copyWeak(&v15, &location);
  v17 = a4;
  v16 = a5;
  -[DLWDNSTunnel lookup:options:ech:queue:block:](v12, "lookup:options:ech:queue:block:", v10, a5, v11, v13, v14);
  objc_release(v13);
  objc_release(v12);
  objc_destroyWeak(&v15);
  objc_destroyWeak(&location);
  objc_release(v11);
  objc_release(v10);
}