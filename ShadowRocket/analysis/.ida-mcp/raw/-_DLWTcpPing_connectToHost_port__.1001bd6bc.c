// -[DLWTcpPing connectToHost:port:] @ 0x1001bd6bc
void __cdecl -[DLWTcpPing connectToHost:port:](DLWTcpPing *self, SEL a2, id a3, unsigned __int16 a4)
{
  id v6; // x19
  int v7; // w23
  OS_dispatch_queue *v8; // x21
  NSObject *v9; // x22
  OS_dispatch_queue *v10; // x20
  id v11; // x19
  _QWORD block[4]; // [xsp+8h] [xbp-78h] BYREF
  id v13; // [xsp+28h] [xbp-58h]
  id v14; // [xsp+30h] [xbp-50h]
  id v15; // [xsp+38h] [xbp-48h] BYREF
  int v16; // [xsp+40h] [xbp-40h]
  unsigned __int16 v17; // [xsp+44h] [xbp-3Ch]
  id location; // [xsp+48h] [xbp-38h] BYREF

  v6 = objc_retain(a3);
  v7 = self->stateIndex + 1;
  self->stateIndex = v7;
  objc_initWeak(&location, self);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWTcpPing queue](self, "queue"));
  v9 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(0, 0));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1001BD7FC;
  block[3] = &unk_100719668;
  v17 = a4;
  v13 = v6;
  v14 = v8;
  v10 = objc_retain(v8);
  v11 = objc_retain(v6);
  objc_copyWeak(&v15, &location);
  v16 = v7;
  dispatch_async(v9, block);
  objc_release(v9);
  objc_destroyWeak(&v15);
  objc_release(v14);
  objc_release(v13);
  objc_release(v10);
  objc_release(v11);
  objc_destroyWeak(&location);
}
