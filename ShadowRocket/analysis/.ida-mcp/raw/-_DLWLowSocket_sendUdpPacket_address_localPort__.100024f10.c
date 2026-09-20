// -[DLWLowSocket sendUdpPacket:address:localPort:] @ 0x100024f10 size=0x114
void __cdecl -[DLWLowSocket sendUdpPacket:address:localPort:](
        DLWLowSocket *self,
        SEL a2,
        id a3,
        id a4,
        unsigned __int16 a5)
{
  id v8; // x20
  id v9; // x21
  OS_dispatch_queue *v10; // x22
  id v11; // x19
  id v12; // x20
  _QWORD block[4]; // [xsp+8h] [xbp-78h] BYREF
  id v14; // [xsp+28h] [xbp-58h]
  id v15; // [xsp+30h] [xbp-50h]
  id v16; // [xsp+38h] [xbp-48h] BYREF
  unsigned __int16 v17; // [xsp+40h] [xbp-40h]
  id location; // [xsp+48h] [xbp-38h] BYREF

  v8 = objc_retain(a3);
  v9 = objc_retain(a4);
  objc_initWeak(&location, self);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_100025038;
  block[3] = &unk_100718F50;
  objc_copyWeak(&v16, &location);
  v14 = v9;
  v15 = v8;
  v17 = a5;
  v11 = objc_retain(v8);
  v12 = objc_retain(v9);
  dispatch_async((dispatch_queue_t)v10, block);
  objc_release(v10);
  objc_release(v15);
  objc_release(v14);
  objc_release(v11);
  objc_release(v12);
  objc_destroyWeak(&v16);
  objc_destroyWeak(&location);
}