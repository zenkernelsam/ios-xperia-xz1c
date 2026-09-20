// -[DLWDNSTunnel lookup:options:ech:queue:block:] @ 0x1000dfe10 size=0x14c
void __cdecl -[DLWDNSTunnel lookup:options:ech:queue:block:](
        DLWDNSTunnel *self,
        SEL a2,
        id a3,
        unsigned __int64 a4,
        id a5,
        id a6,
        id a7)
{
  id v12; // x24
  id v13; // x21
  id v14; // x20
  id v15; // x19
  OS_dispatch_queue *v16; // x25
  id v17; // x19
  id v18; // x20
  id v19; // x21
  id v20; // x22
  _QWORD v21[5]; // [xsp+0h] [xbp-90h] BYREF
  id v22; // [xsp+28h] [xbp-68h]
  id v23; // [xsp+30h] [xbp-60h]
  id v24; // [xsp+38h] [xbp-58h]
  id v25; // [xsp+40h] [xbp-50h]
  unsigned __int64 v26; // [xsp+48h] [xbp-48h]

  v12 = objc_retain(a3);
  v13 = objc_retain(a5);
  v14 = objc_retain(a6);
  v15 = objc_retain(a7);
  v16 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queue](self, "queue"));
  v21[0] = _NSConcreteStackBlock;
  v21[1] = 3254779904LL;
  v21[2] = sub_1000DFF5C;
  v21[3] = &unk_10071B4F8;
  v21[4] = self;
  v22 = v12;
  v23 = v13;
  v24 = v14;
  v25 = v15;
  v26 = a4;
  v17 = objc_retain(v15);
  v18 = objc_retain(v14);
  v19 = objc_retain(v13);
  v20 = objc_retain(v12);
  dispatch_async((dispatch_queue_t)v16, v21);
  objc_release(v16);
  objc_release(v25);
  objc_release(v24);
  objc_release(v23);
  objc_release(v22);
  objc_release(v17);
  objc_release(v18);
  objc_release(v19);
  objc_release(v20);
}