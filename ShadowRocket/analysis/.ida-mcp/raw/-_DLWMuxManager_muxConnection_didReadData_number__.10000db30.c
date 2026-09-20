// -[DLWMuxManager muxConnection:didReadData:number:] @ 0x10000db30
void __cdecl -[DLWMuxManager muxConnection:didReadData:number:](
        DLWMuxManager *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int64 a5)
{
  id v8; // x22
  id v9; // x20
  OS_dispatch_queue *v10; // x23
  id v11; // x19
  id v12; // x20
  _QWORD v13[5]; // [xsp+0h] [xbp-70h] BYREF
  id v14; // [xsp+28h] [xbp-48h]
  id v15; // [xsp+30h] [xbp-40h]
  unsigned __int64 v16; // [xsp+38h] [xbp-38h]

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxManager queue](self, "queue"));
  v13[0] = _NSConcreteStackBlock;
  v13[1] = 3254779904LL;
  v13[2] = sub_10000DC18;
  v13[3] = &unk_1007188F0;
  v13[4] = self;
  v14 = v8;
  v15 = v9;
  v16 = a5;
  v11 = objc_retain(v9);
  v12 = objc_retain(v8);
  dispatch_async((dispatch_queue_t)v10, v13);
  objc_release(v10);
  objc_release(v15);
  objc_release(v14);
  objc_release(v11);
  objc_release(v12);
}
