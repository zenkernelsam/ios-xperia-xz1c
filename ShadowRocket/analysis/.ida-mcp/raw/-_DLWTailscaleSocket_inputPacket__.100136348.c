// -[DLWTailscaleSocket inputPacket:] @ 0x100136348
void __cdecl -[DLWTailscaleSocket inputPacket:](DLWTailscaleSocket *self, SEL a2, id a3)
{
  id v4; // x19
  OS_dispatch_queue *v5; // x20
  _QWORD block[4]; // [xsp+8h] [xbp-58h] BYREF
  id v7; // [xsp+28h] [xbp-38h]
  id v8; // [xsp+30h] [xbp-30h] BYREF
  id location; // [xsp+38h] [xbp-28h] BYREF

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") && !self->_sessionDealloc )
  {
    objc_initWeak(&location, self);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWLowSocket queue](self, "queue"));
    block[0] = _NSConcreteStackBlock;
    block[1] = 3254779904LL;
    block[2] = sub_100136448;
    block[3] = &unk_100718F80;
    objc_copyWeak(&v8, &location);
    v7 = objc_retain(v4);
    dispatch_async((dispatch_queue_t)v5, block);
    objc_release(v5);
    objc_release(v7);
    objc_destroyWeak(&v8);
    objc_destroyWeak(&location);
  }
  objc_release(v4);
}
