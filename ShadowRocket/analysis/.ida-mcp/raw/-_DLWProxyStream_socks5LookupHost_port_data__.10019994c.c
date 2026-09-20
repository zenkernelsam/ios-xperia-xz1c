// -[DLWProxyStream socks5LookupHost:port:data:] @ 0x10019994c
void __cdecl -[DLWProxyStream socks5LookupHost:port:data:](
        DLWProxyStream *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        id a5)
{
  id v8; // x23
  id v9; // x21
  DLWDNSTunnel *v10; // x19
  OS_dispatch_queue *v11; // x22
  id v12; // x23
  id v13; // x20
  _QWORD v14[4]; // [xsp+8h] [xbp-78h] BYREF
  id v15; // [xsp+28h] [xbp-58h]
  id v16; // [xsp+30h] [xbp-50h]
  id v17; // [xsp+38h] [xbp-48h] BYREF
  unsigned __int16 v18; // [xsp+40h] [xbp-40h]
  id location; // [xsp+48h] [xbp-38h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a5);
  objc_initWeak(&location, self);
  v10 = objc_retainAutoreleasedReturnValue(+[DLWDNSTunnel sharedInstance](&OBJC_CLASS___DLWDNSTunnel, "sharedInstance"));
  v11 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream queue](self, "queue"));
  v14[0] = _NSConcreteStackBlock;
  v14[1] = 3254779904LL;
  v14[2] = sub_100199AB0;
  v14[3] = &unk_10071BB80;
  objc_copyWeak(&v17, &location);
  v12 = objc_retain(v8);
  v15 = v12;
  v18 = a4;
  v13 = objc_retain(v9);
  v16 = v13;
  -[DLWDNSTunnel lookup:queue:block:](v10, "lookup:queue:block:", v12, v11, v14);
  objc_release(v11);
  objc_release(v10);
  objc_release(v16);
  objc_release(v15);
  objc_destroyWeak(&v17);
  objc_destroyWeak(&location);
  objc_release(v13);
  objc_release(v12);
}
