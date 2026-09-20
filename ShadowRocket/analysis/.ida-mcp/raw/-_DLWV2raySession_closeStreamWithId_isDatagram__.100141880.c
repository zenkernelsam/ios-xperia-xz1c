// -[DLWV2raySession closeStreamWithId:isDatagram:] @ 0x100141880 size=0xbc
void __cdecl -[DLWV2raySession closeStreamWithId:isDatagram:](DLWV2raySession *self, SEL a2, unsigned int a3, bool a4)
{
  OS_dispatch_queue *v7; // x21
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v9; // [xsp+28h] [xbp-38h] BYREF
  unsigned int v10; // [xsp+30h] [xbp-30h]
  bool v11; // [xsp+34h] [xbp-2Ch]
  id location; // [xsp+38h] [xbp-28h] BYREF

  objc_initWeak(&location, self);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_100141950;
  block[3] = &unk_10071C090;
  objc_copyWeak(&v9, &location);
  v11 = a4;
  v10 = a3;
  dispatch_async((dispatch_queue_t)v7, block);
  objc_release(v7);
  objc_destroyWeak(&v9);
  objc_destroyWeak(&location);
}