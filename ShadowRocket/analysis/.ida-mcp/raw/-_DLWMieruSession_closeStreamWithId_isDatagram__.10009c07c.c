// -[DLWMieruSession closeStreamWithId:isDatagram:] @ 0x10009c07c size=0xbc
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWMieruSession closeStreamWithId:isDatagram:](DLWMieruSession *self, SEL a2, unsigned int a3, bool a4)
{
  OS_dispatch_queue *v6; // x20
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v8; // [xsp+28h] [xbp-38h] BYREF
  unsigned int v9; // [xsp+30h] [xbp-30h]
  id location; // [xsp+38h] [xbp-28h] BYREF

  -[DLWMuxSession setWaitingForFIN:](self, "setWaitingForFIN:", 1, a4);
  objc_initWeak(&location, self);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession queue](self, "queue"));
  block[0] = _NSConcreteStackBlock;
  block[1] = 3254779904LL;
  block[2] = sub_10009C14C;
  block[3] = &unk_100719818;
  objc_copyWeak(&v8, &location);
  v9 = a3;
  dispatch_async((dispatch_queue_t)v6, block);
  objc_release(v6);
  objc_destroyWeak(&v8);
  objc_destroyWeak(&location);
}