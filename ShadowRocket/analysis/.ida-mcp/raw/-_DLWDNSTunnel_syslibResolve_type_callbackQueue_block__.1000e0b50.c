// -[DLWDNSTunnel syslibResolve:type:callbackQueue:block:] @ 0x1000e0b50 size=0x11c
void __cdecl -[DLWDNSTunnel syslibResolve:type:callbackQueue:block:](
        DLWDNSTunnel *self,
        SEL a2,
        id a3,
        int a4,
        id a5,
        id a6)
{
  id v10; // x23
  id v11; // x20
  id v12; // x19
  NSObject *v13; // x24
  id v14; // x20
  id v15; // x19
  id v16; // x21
  _QWORD block[4]; // [xsp+8h] [xbp-78h] BYREF
  id v18; // [xsp+28h] [xbp-58h]
  DLWDNSTunnel *v19; // [xsp+30h] [xbp-50h]
  id v20; // [xsp+38h] [xbp-48h]
  id v21; // [xsp+40h] [xbp-40h]
  int v22; // [xsp+48h] [xbp-38h]

  v10 = objc_retain(a3);
  v11 = objc_retain(a5);
  v12 = objc_retain(a6);
  v13 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(0, 0));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1000E0C6C;
  block[3] = &unk_10071B528;
  v22 = a4;
  v18 = v10;
  v19 = self;
  v20 = v11;
  v21 = v12;
  v14 = objc_retain(v11);
  v15 = objc_retain(v12);
  v16 = objc_retain(v10);
  dispatch_async(v13, block);
  objc_release(v13);
  objc_release(v20);
  objc_release(v21);
  objc_release(v18);
  objc_release(v14);
  objc_release(v15);
  objc_release(v16);
}