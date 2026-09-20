// -[DLWDNSTunnel lookupECH:queue:block:] @ 0x1000dffbc size=0x110
void __cdecl -[DLWDNSTunnel lookupECH:queue:block:](DLWDNSTunnel *self, SEL a2, id a3, id a4, id a5)
{
  id v8; // x22
  id v9; // x20
  id v10; // x19
  OS_dispatch_queue *v11; // x23
  id v12; // x19
  id v13; // x20
  id v14; // x21
  _QWORD v15[5]; // [xsp+0h] [xbp-70h] BYREF
  id v16; // [xsp+28h] [xbp-48h]
  id v17; // [xsp+30h] [xbp-40h]
  id v18; // [xsp+38h] [xbp-38h]

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retain(a5);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queue](self, "queue"));
  v15[0] = _NSConcreteStackBlock;
  v15[1] = 3254779904LL;
  v15[2] = sub_1000E00CC;
  v15[3] = &unk_1007187A0;
  v15[4] = self;
  v16 = v8;
  v17 = v9;
  v18 = v10;
  v12 = objc_retain(v10);
  v13 = objc_retain(v9);
  v14 = objc_retain(v8);
  dispatch_async((dispatch_queue_t)v11, v15);
  objc_release(v11);
  objc_release(v18);
  objc_release(v17);
  objc_release(v16);
  objc_release(v12);
  objc_release(v13);
  objc_release(v14);
}