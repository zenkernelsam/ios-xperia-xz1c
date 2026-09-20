// -[DLWTunnelControlDispatcher handleStatsRequest:packet:] @ 0x1001dde44 size=0x10c
void __cdecl -[DLWTunnelControlDispatcher handleStatsRequest:packet:](
        DLWTunnelControlDispatcher *self,
        SEL a2,
        id a3,
        id a4)
{
  id v6; // x20
  id v7; // x21
  DLWNetworkUsage *v8; // x19
  id v9; // x20
  id v10; // x21
  _QWORD v11[4]; // [xsp+0h] [xbp-60h] BYREF
  id v12; // [xsp+20h] [xbp-40h]
  id v13; // [xsp+28h] [xbp-38h]
  id v14; // [xsp+30h] [xbp-30h] BYREF
  id location; // [xsp+38h] [xbp-28h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  objc_initWeak(&location, self);
  v8 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  v11[0] = _NSConcreteStackBlock;
  v11[1] = 3254779904LL;
  v11[2] = sub_1001DDF74;
  v11[3] = &unk_10071DF50;
  objc_copyWeak(&v14, &location);
  v9 = objc_retain(v6);
  v12 = v9;
  v10 = objc_retain(v7);
  v13 = v10;
  -[DLWNetworkUsage readJSONWithBlock:](v8, "readJSONWithBlock:", v11);
  objc_release(v8);
  objc_release(v13);
  objc_release(v12);
  objc_destroyWeak(&v14);
  objc_destroyWeak(&location);
  objc_release(v10);
  objc_release(v9);
}