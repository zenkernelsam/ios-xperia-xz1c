// -[DLWRoutingManager fallbackWithGroup:block:] @ 0x10014cb88
void __cdecl -[DLWRoutingManager fallbackWithGroup:block:](DLWRoutingManager *self, SEL a2, id a3, id a4)
{
  id v6; // x21
  id v7; // x19
  OS_dispatch_queue *v8; // x22
  id v9; // x19
  id v10; // x20
  _QWORD block[5]; // [xsp+8h] [xbp-58h] BYREF
  id v12; // [xsp+30h] [xbp-30h]
  id v13; // [xsp+38h] [xbp-28h]

  v6 = objc_retain(a3);
  v7 = objc_retain(a4);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWRoutingManager queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_10014CC64;
  block[3] = &unk_10071AEA0;
  block[4] = self;
  v12 = v6;
  v13 = v7;
  v9 = objc_retain(v7);
  v10 = objc_retain(v6);
  dispatch_async((dispatch_queue_t)v8, block);
  objc_release(v8);
  objc_release(v13);
  objc_release(v12);
  objc_release(v9);
  objc_release(v10);
}
