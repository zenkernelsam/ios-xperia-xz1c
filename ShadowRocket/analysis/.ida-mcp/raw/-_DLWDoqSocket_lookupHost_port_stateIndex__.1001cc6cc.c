// -[DLWDoqSocket lookupHost:port:stateIndex:] @ 0x1001cc6cc size=0x11c
void __cdecl -[DLWDoqSocket lookupHost:port:stateIndex:](
        DLWDoqSocket *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        int a5)
{
  id v8; // x23
  DLWDNSTunnel *v9; // x19
  OS_dispatch_queue *v10; // x22
  id v11; // x21
  _QWORD v12[4]; // [xsp+0h] [xbp-70h] BYREF
  id v13; // [xsp+20h] [xbp-50h]
  id v14; // [xsp+28h] [xbp-48h] BYREF
  int v15; // [xsp+30h] [xbp-40h]
  unsigned __int16 v16; // [xsp+34h] [xbp-3Ch]
  id location; // [xsp+38h] [xbp-38h] BYREF

  v8 = objc_retain(a3);
  objc_initWeak(&location, self);
  v9 = objc_retainAutoreleasedReturnValue(+[DLWDNSTunnel sharedInstance](&OBJC_CLASS___DLWDNSTunnel, "sharedInstance"));
  v10 = objc_retainAutoreleasedReturnValue(-[DLWDNSBaseSocket queue](self, "queue"));
  v12[0] = _NSConcreteStackBlock;
  v12[1] = 3254779904LL;
  v12[2] = sub_1001CC80C;
  v12[3] = &unk_10071DE60;
  objc_copyWeak(&v14, &location);
  v16 = a4;
  v11 = objc_retain(v8);
  v13 = v11;
  v15 = a5;
  -[DLWDNSTunnel lookup:options:queue:block:](v9, "lookup:options:queue:block:", v11, 128, v10, v12);
  objc_release(v10);
  objc_release(v9);
  objc_release(v13);
  objc_destroyWeak(&v14);
  objc_destroyWeak(&location);
  objc_release(v11);
}