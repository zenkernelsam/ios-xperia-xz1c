// -[DLWTUICSession closeStreamWithId:isDatagram:] @ 0x10009aa38 size=0xfc
void __cdecl -[DLWTUICSession closeStreamWithId:isDatagram:](DLWTUICSession *self, SEL a2, unsigned int a3, bool a4)
{
  NSNumber *v7; // x21
  OS_dispatch_queue *v8; // x22
  NSNumber *v9; // x19
  _QWORD v10[4]; // [xsp+0h] [xbp-70h] BYREF
  id v11; // [xsp+20h] [xbp-50h]
  id v12; // [xsp+28h] [xbp-48h] BYREF
  unsigned int v13; // [xsp+30h] [xbp-40h]
  bool v14; // [xsp+34h] [xbp-3Ch]
  id location; // [xsp+38h] [xbp-38h] BYREF

  v7 = objc_retainAutoreleasedReturnValue(+[NSNumber numberWithUnsignedInt:](&OBJC_CLASS___NSNumber, "numberWithUnsignedInt:"));
  objc_initWeak(&location, self);
  v8 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  v10[0] = _NSConcreteStackBlock;
  v10[1] = 3254779904LL;
  v10[2] = sub_10009AB48;
  v10[3] = &unk_10071A5E0;
  objc_copyWeak(&v12, &location);
  v11 = v7;
  v14 = a4;
  v13 = a3;
  v9 = objc_retain(v7);
  dispatch_async((dispatch_queue_t)v8, v10);
  objc_release(v8);
  objc_release(v11);
  objc_release(v9);
  objc_destroyWeak(&v12);
  objc_destroyWeak(&location);
}