// -[DLWSSHSession connectSocket:address:stateIndex:] @ 0x1000e5b8c size=0x124
void __cdecl -[DLWSSHSession connectSocket:address:stateIndex:](DLWSSHSession *self, SEL a2, int a3, id a4, int a5)
{
  id v8; // x21
  OS_dispatch_queue *v9; // x23
  NSObject *v10; // x20
  OS_dispatch_queue *v11; // x22
  id v12; // x21
  _QWORD block[4]; // [xsp+8h] [xbp-78h] BYREF
  id v14; // [xsp+28h] [xbp-58h]
  id v15; // [xsp+30h] [xbp-50h]
  id v16; // [xsp+38h] [xbp-48h] BYREF
  int v17; // [xsp+40h] [xbp-40h]
  int v18; // [xsp+44h] [xbp-3Ch]
  id location; // [xsp+48h] [xbp-38h] BYREF

  v8 = objc_retain(a4);
  objc_initWeak(&location, self);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  v10 = objc_retainAutoreleasedReturnValue(dispatch_get_global_queue(0, 0));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1000E5CC4;
  block[3] = &unk_10071B5D8;
  v17 = a3;
  v14 = v8;
  v15 = v9;
  v11 = objc_retain(v9);
  v12 = objc_retain(v8);
  objc_copyWeak(&v16, &location);
  v18 = a5;
  dispatch_async(v10, block);
  objc_destroyWeak(&v16);
  objc_release(v15);
  objc_release(v14);
  objc_release(v11);
  objc_release(v12);
  objc_release(v10);
  objc_destroyWeak(&location);
}