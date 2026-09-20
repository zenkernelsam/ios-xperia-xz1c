// -[DLWLowSocket lookup:type:queue:block:] @ 0x100027634 size=0x144
void __cdecl -[DLWLowSocket lookup:type:queue:block:](DLWLowSocket *self, SEL a2, id a3, int a4, id a5, id a6)
{
  id v10; // x19
  id v11; // x22
  id v12; // x23
  OS_dispatch_queue *v13; // x21
  id v14; // x20
  id v15; // x22
  id v16; // x19
  _QWORD v17[4]; // [xsp+0h] [xbp-80h] BYREF
  id v18; // [xsp+20h] [xbp-60h]
  id v19; // [xsp+28h] [xbp-58h]
  id v20; // [xsp+30h] [xbp-50h]
  id v21; // [xsp+38h] [xbp-48h] BYREF
  int v22; // [xsp+40h] [xbp-40h]
  id location; // [xsp+48h] [xbp-38h] BYREF

  v10 = objc_retain(a3);
  v11 = objc_retain(a5);
  v12 = objc_retain(a6);
  objc_initWeak(&location, self);
  v13 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
  v17[0] = _NSConcreteStackBlock;
  v17[1] = 3254779904LL;
  v17[2] = sub_10002778C;
  v17[3] = &unk_1007190A0;
  objc_copyWeak(&v21, &location);
  v19 = v11;
  v20 = v12;
  v18 = v10;
  v22 = a4;
  v14 = objc_retain(v11);
  v15 = objc_retain(v12);
  v16 = objc_retain(v10);
  dispatch_async((dispatch_queue_t)v13, v17);
  objc_release(v13);
  objc_release(v19);
  objc_release(v20);
  objc_release(v18);
  objc_release(v14);
  objc_release(v15);
  objc_release(v16);
  objc_destroyWeak(&v21);
  objc_destroyWeak(&location);
}