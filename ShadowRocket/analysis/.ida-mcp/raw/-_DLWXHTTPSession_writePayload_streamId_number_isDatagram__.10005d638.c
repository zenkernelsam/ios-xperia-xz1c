// -[DLWXHTTPSession writePayload:streamId:number:isDatagram:] @ 0x10005d638 size=0xc4
void __cdecl -[DLWXHTTPSession writePayload:streamId:number:isDatagram:](
        DLWXHTTPSession *self,
        SEL a2,
        id a3,
        unsigned int a4,
        unsigned __int64 a5,
        bool a6)
{
  id v9; // x22
  OS_dispatch_queue *v10; // x23
  id v11; // x19
  _QWORD v12[5]; // [xsp+0h] [xbp-70h] BYREF
  id v13; // [xsp+28h] [xbp-48h]
  unsigned __int64 v14; // [xsp+30h] [xbp-40h]
  unsigned int v15; // [xsp+38h] [xbp-38h]

  v9 = objc_retain(a3);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  v12[0] = _NSConcreteStackBlock;
  v12[1] = 3254779904LL;
  v12[2] = sub_10005D6FC;
  v12[3] = &unk_100718AC0;
  v15 = a4;
  v12[4] = self;
  v13 = v9;
  v14 = a5;
  v11 = objc_retain(v9);
  dispatch_async((dispatch_queue_t)v10, v12);
  objc_release(v10);
  objc_release(v13);
  objc_release(v11);
}