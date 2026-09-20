// -[DLWOpenConnectSocket start] @ 0x10011f91c
void __cdecl -[DLWOpenConnectSocket start](DLWOpenConnectSocket *self, SEL a2)
{
  OS_dispatch_queue *v3; // x20
  _QWORD block[5]; // [xsp+8h] [xbp-38h] BYREF

  if ( !-[DLWOpenConnectSocket sessionState](self, "sessionState") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_10011F99C;
    block[3] = &unk_100718448;
    block[4] = self;
    dispatch_async((dispatch_queue_t)v3, block);
    objc_release(v3);
  }
}
