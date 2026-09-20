// -[DLWDNSTunnel lookup:options:queue:block:] @ 0x1000dfce4 size=0x118
void __cdecl -[DLWDNSTunnel lookup:options:queue:block:](
        DLWDNSTunnel *self,
        SEL a2,
        id a3,
        unsigned __int64 a4,
        id a5,
        id a6)
{
  id v10; // x23
  id v11; // x20
  id v12; // x19
  OS_dispatch_queue *v13; // x24
  id v14; // x19
  id v15; // x20
  id v16; // x21
  _QWORD block[5]; // [xsp+8h] [xbp-78h] BYREF
  id v18; // [xsp+30h] [xbp-50h]
  id v19; // [xsp+38h] [xbp-48h]
  id v20; // [xsp+40h] [xbp-40h]
  unsigned __int64 v21; // [xsp+48h] [xbp-38h]

  v10 = objc_retain(a3);
  v11 = objc_retain(a5);
  v12 = objc_retain(a6);
  v13 = objc_retainAutoreleasedReturnValue(-[DLWDNSTunnel queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1000DFDFC;
  block[3] = &unk_10071B4C8;
  block[4] = self;
  v18 = v10;
  v20 = v12;
  v21 = a4;
  v19 = v11;
  v14 = objc_retain(v12);
  v15 = objc_retain(v11);
  v16 = objc_retain(v10);
  dispatch_async((dispatch_queue_t)v13, block);
  objc_release(v13);
  objc_release(v20);
  objc_release(v19);
  objc_release(v18);
  objc_release(v14);
  objc_release(v15);
  objc_release(v16);
}