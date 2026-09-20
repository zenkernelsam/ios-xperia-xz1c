// -[DLWLwipContext configureWithIPv4Address:IPv6Address:mtu:] @ 0x1001aa314
void __cdecl -[DLWLwipContext configureWithIPv4Address:IPv6Address:mtu:](
        DLWLwipContext *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  id v8; // x22
  void *v9; // x21
  void *v10; // x23
  id v11; // x20
  id v12; // x21
  void ***v13; // x22
  __int64 v14; // x1
  OS_dispatch_queue *v15; // x19
  void **v16; // [xsp+0h] [xbp-70h] BYREF
  __int64 v17; // [xsp+8h] [xbp-68h]
  __int64 (__fastcall *v18)(); // [xsp+10h] [xbp-60h]
  void *v19; // [xsp+18h] [xbp-58h]
  DLWLwipContext *v20; // [xsp+20h] [xbp-50h]
  id v21; // [xsp+28h] [xbp-48h]
  id v22; // [xsp+30h] [xbp-40h]
  __int64 v23; // [xsp+38h] [xbp-38h]

  v8 = objc_retain(a4);
  v9 = objc_msgSend(a3, "copy");
  v10 = objc_msgSend(v8, "copy");
  objc_release(v8);
  v16 = _NSConcreteStackBlock;
  v17 = 3254779904LL;
  v18 = sub_1001AA43C;
  v19 = &unk_100718AF0;
  v20 = self;
  v21 = v9;
  v22 = v10;
  LOWORD(v23) = a5;
  v11 = objc_retain(v10);
  v12 = objc_retain(v9);
  v13 = objc_retainBlock(&v16);
  if ( (unsigned int)sub_1000B8268(v13, v14) )
  {
    ((void (__fastcall *)(void ***))v13[2])(v13);
  }
  else
  {
    v15 = objc_retainAutoreleasedReturnValue(-[DLWLwipContext queue](self, "queue", v16, v17, v18, v19, v20, v21, v22, v23));
    dispatch_sync((dispatch_queue_t)v15, v13);
    objc_release(v15);
  }
  objc_release(v13);
  objc_release(v22);
  objc_release(v21);
  objc_release(v11);
  objc_release(v12);
}
