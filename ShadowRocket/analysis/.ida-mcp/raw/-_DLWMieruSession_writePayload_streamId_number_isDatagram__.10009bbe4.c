// -[DLWMieruSession writePayload:streamId:number:isDatagram:] @ 0x10009bbe4 size=0xe0
void __cdecl -[DLWMieruSession writePayload:streamId:number:isDatagram:](
        DLWMieruSession *self,
        SEL a2,
        id a3,
        unsigned int a4,
        unsigned __int64 a5,
        bool a6)
{
  id v8; // x20
  OS_dispatch_queue *v9; // x21
  id v10; // x19
  _QWORD v11[4]; // [xsp+0h] [xbp-60h] BYREF
  id v12; // [xsp+20h] [xbp-40h]
  id v13; // [xsp+28h] [xbp-38h] BYREF
  unsigned int v14; // [xsp+30h] [xbp-30h]
  id location; // [xsp+38h] [xbp-28h] BYREF

  v8 = objc_retain(a3);
  objc_initWeak(&location, self);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  v11[0] = _NSConcreteStackBlock;
  v11[1] = 3254779904LL;
  v11[2] = sub_10009BCD8;
  v11[3] = &unk_1007189D0;
  objc_copyWeak(&v13, &location);
  v12 = v8;
  v14 = a4;
  v10 = objc_retain(v8);
  dispatch_async((dispatch_queue_t)v9, v11);
  objc_release(v9);
  objc_release(v12);
  objc_release(v10);
  objc_destroyWeak(&v13);
  objc_destroyWeak(&location);
}