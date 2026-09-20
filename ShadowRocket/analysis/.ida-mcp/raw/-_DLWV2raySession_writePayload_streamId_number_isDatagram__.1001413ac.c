// -[DLWV2raySession writePayload:streamId:number:isDatagram:] @ 0x1001413ac size=0xf8
void __cdecl -[DLWV2raySession writePayload:streamId:number:isDatagram:](
        DLWV2raySession *self,
        SEL a2,
        id a3,
        unsigned int a4,
        unsigned __int64 a5,
        bool a6)
{
  id v10; // x22
  OS_dispatch_queue *v11; // x23
  id v12; // x19
  _QWORD block[4]; // [xsp+8h] [xbp-78h] BYREF
  id v14; // [xsp+28h] [xbp-58h]
  id v15[2]; // [xsp+30h] [xbp-50h] BYREF
  unsigned int v16; // [xsp+40h] [xbp-40h]
  bool v17; // [xsp+44h] [xbp-3Ch]
  id location; // [xsp+48h] [xbp-38h] BYREF

  v10 = objc_retain(a3);
  objc_initWeak(&location, self);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1001414B8;
  block[3] = &unk_10071C060;
  objc_copyWeak(v15, &location);
  v17 = a6;
  v16 = a4;
  v15[1] = (id)a5;
  v14 = v10;
  v12 = objc_retain(v10);
  dispatch_async((dispatch_queue_t)v11, block);
  objc_release(v11);
  objc_release(v14);
  objc_release(v12);
  objc_destroyWeak(v15);
  objc_destroyWeak(&location);
}