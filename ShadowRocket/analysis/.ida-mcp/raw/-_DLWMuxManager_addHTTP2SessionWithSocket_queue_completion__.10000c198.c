// -[DLWMuxManager addHTTP2SessionWithSocket:queue:completion:] @ 0x10000c198 size=0x110
void __cdecl -[DLWMuxManager addHTTP2SessionWithSocket:queue:completion:](
        DLWMuxManager *self,
        SEL a2,
        id a3,
        id a4,
        id a5)
{
  id v8; // x22
  id v9; // x20
  id v10; // x19
  OS_dispatch_queue *v11; // x23
  id v12; // x19
  id v13; // x21
  id v14; // x20
  _QWORD v15[4]; // [xsp+0h] [xbp-70h] BYREF
  id v16; // [xsp+20h] [xbp-50h]
  DLWMuxManager *v17; // [xsp+28h] [xbp-48h]
  id v18; // [xsp+30h] [xbp-40h]
  id v19; // [xsp+38h] [xbp-38h]

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxManager queue](self, "queue"));
  v15[0] = _NSConcreteStackBlock;
  v15[1] = 3254779904LL;
  v15[2] = sub_10000C2A8;
  v15[3] = &unk_1007187A0;
  v16 = v9;
  v17 = self;
  v18 = v8;
  v19 = v10;
  v12 = objc_retain(v10);
  v13 = objc_retain(v8);
  v14 = objc_retain(v9);
  dispatch_async((dispatch_queue_t)v11, v15);
  objc_release(v11);
  objc_release(v19);
  objc_release(v18);
  objc_release(v16);
  objc_release(v12);
  objc_release(v13);
  objc_release(v14);
}