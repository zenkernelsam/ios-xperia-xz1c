// -[DLWUdpSocket connectToAddress:toInterface:] @ 0x10001f468
void __cdecl -[DLWUdpSocket connectToAddress:toInterface:](DLWUdpSocket *self, SEL a2, id a3, unsigned int a4)
{
  id v6; // x21
  OS_dispatch_queue *v7; // x22
  id v8; // x19
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v10; // [xsp+28h] [xbp-38h]
  DLWUdpSocket *v11; // [xsp+30h] [xbp-30h]
  unsigned int v12; // [xsp+38h] [xbp-28h]

  v6 = objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWUdpSocket queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_10001F51C;
  block[3] = &unk_100718860;
  v10 = v6;
  v11 = self;
  v12 = a4;
  v8 = objc_retain(v6);
  dispatch_async((dispatch_queue_t)v7, block);
  objc_release(v7);
  objc_release(v10);
  objc_release(v8);
}
