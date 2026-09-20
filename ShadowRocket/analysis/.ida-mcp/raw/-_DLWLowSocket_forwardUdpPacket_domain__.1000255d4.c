// -[DLWLowSocket forwardUdpPacket:domain:] @ 0x1000255d4 size=0x104
void __cdecl -[DLWLowSocket forwardUdpPacket:domain:](DLWLowSocket *self, SEL a2, id a3, id a4)
{
  id v6; // x19
  id v7; // x21
  OS_dispatch_queue *v8; // x20
  id v9; // x21
  id v10; // x19
  _QWORD v11[4]; // [xsp+0h] [xbp-60h] BYREF
  id v12; // [xsp+20h] [xbp-40h]
  id v13; // [xsp+28h] [xbp-38h]
  id v14; // [xsp+30h] [xbp-30h] BYREF
  id location; // [xsp+38h] [xbp-28h] BYREF

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  objc_initWeak(&location, self);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
  v11[0] = _NSConcreteStackBlock;
  v11[1] = 3254779904LL;
  v11[2] = sub_1000256EC;
  v11[3] = &unk_100718FB0;
  objc_copyWeak(&v14, &location);
  v12 = v6;
  v13 = v7;
  v9 = objc_retain(v7);
  v10 = objc_retain(v6);
  dispatch_async((dispatch_queue_t)v8, v11);
  objc_release(v8);
  objc_release(v13);
  objc_release(v12);
  objc_release(v9);
  objc_release(v10);
  objc_destroyWeak(&v14);
  objc_destroyWeak(&location);
}