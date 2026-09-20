// -[DLWIcmpPing connectToHost:] @ 0x100161dcc
void __cdecl -[DLWIcmpPing connectToHost:](DLWIcmpPing *self, SEL a2, id a3)
{
  id v4; // x19
  int v5; // w22
  OS_dispatch_queue *v6; // x20
  NSObject *v7; // x21
  OS_dispatch_queue *v8; // x20
  id v9; // x19
  _QWORD block[4]; // [xsp+8h] [xbp-78h] BYREF
  id v11; // [xsp+28h] [xbp-58h]
  id v12; // [xsp+30h] [xbp-50h]
  id v13; // [xsp+38h] [xbp-48h] BYREF
  int v14; // [xsp+40h] [xbp-40h]
  id location; // [xsp+48h] [xbp-38h] BYREF

  v4 = objc_retain(a3);
  v5 = self->stateIndex + 1;
  self->stateIndex = v5;
  objc_initWeak(&location, self);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWIcmpPing queue](self, "queue"));
  v7 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(0, 0));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_100161F04;
  block[3] = &unk_100719E38;
  v11 = v4;
  v12 = v6;
  v8 = objc_retain(v6);
  v9 = objc_retain(v4);
  objc_copyWeak(&v13, &location);
  v14 = v5;
  dispatch_async(v7, block);
  objc_release(v7);
  objc_destroyWeak(&v13);
  objc_release(v12);
  objc_release(v11);
  objc_release(v8);
  objc_release(v9);
  objc_destroyWeak(&location);
}
