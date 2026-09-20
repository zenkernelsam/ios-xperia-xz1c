// -[DLWMieruSession addStream:] @ 0x10009ba2c size=0xd8
void __cdecl -[DLWMieruSession addStream:](DLWMieruSession *self, SEL a2, id a3)
{
  id v4; // x19
  OS_dispatch_queue *v5; // x20
  id v6; // x19
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v8; // [xsp+28h] [xbp-38h]
  id v9; // [xsp+30h] [xbp-30h] BYREF
  id location; // [xsp+38h] [xbp-28h] BYREF

  v4 = objc_retain(a3);
  objc_initWeak(&location, self);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_10009BB18;
  block[3] = &unk_100718F80;
  objc_copyWeak(&v9, &location);
  v8 = v4;
  v6 = objc_retain(v4);
  dispatch_async((dispatch_queue_t)v5, block);
  objc_release(v5);
  objc_release(v8);
  objc_release(v6);
  objc_destroyWeak(&v9);
  objc_destroyWeak(&location);
}