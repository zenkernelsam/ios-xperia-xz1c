// -[DLWMkcpConnection writeData:withStreamId:] @ 0x10044d854
void __cdecl -[DLWMkcpConnection writeData:withStreamId:](DLWMkcpConnection *self, SEL a2, id a3, unsigned int a4)
{
  id v6; // x21
  OS_dispatch_queue *v7; // x22
  id v8; // x19
  _QWORD block[5]; // [xsp+8h] [xbp-58h] BYREF
  id v10; // [xsp+30h] [xbp-30h]
  unsigned int v11; // [xsp+38h] [xbp-28h]

  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMkcpConnection queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_10044D908;
  block[3] = &unk_100718860;
  block[4] = self;
  v10 = v6;
  v11 = a4;
  v8 = objc_retain(v6);
  dispatch_async((dispatch_queue_t)v7, block);
  objc_release(v7);
  objc_release(v10);
  objc_release(v8);
}
