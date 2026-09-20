// -[DLWHTTP3Session writePayload:streamId:number:isDatagram:] @ 0x1000570ec size=0xf0
void __cdecl -[DLWHTTP3Session writePayload:streamId:number:isDatagram:](
        DLWHTTP3Session *self,
        SEL a2,
        id a3,
        unsigned int a4,
        unsigned __int64 a5,
        bool a6)
{
  id v9; // x21
  OS_dispatch_queue *v10; // x22
  id v11; // x19
  _QWORD block[4]; // [xsp+8h] [xbp-78h] BYREF
  id v13; // [xsp+28h] [xbp-58h]
  id v14[2]; // [xsp+30h] [xbp-50h] BYREF
  unsigned int v15; // [xsp+40h] [xbp-40h]
  id location; // [xsp+48h] [xbp-38h] BYREF

  v9 = objc_retain(a3);
  objc_initWeak(&location, self);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_1000571F0;
  block[3] = &unk_100719B48;
  objc_copyWeak(v14, &location);
  v14[1] = (id)a5;
  v13 = v9;
  v15 = a4;
  v11 = objc_retain(v9);
  dispatch_async((dispatch_queue_t)v10, block);
  objc_release(v10);
  objc_release(v13);
  objc_release(v11);
  objc_destroyWeak(v14);
  objc_destroyWeak(&location);
}