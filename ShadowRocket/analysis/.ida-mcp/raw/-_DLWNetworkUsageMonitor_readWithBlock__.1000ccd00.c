// -[DLWNetworkUsageMonitor readWithBlock:] @ 0x1000ccd00
void __cdecl -[DLWNetworkUsageMonitor readWithBlock:](DLWNetworkUsageMonitor *self, SEL a2, id a3)
{
  id v4; // x0
  void (__fastcall **v5)(_QWORD, _QWORD); // x19
  void *v6; // x0
  id v7; // x8
  id v8; // x21
  id v9; // x0
  _QWORD block[5]; // [xsp+8h] [xbp-88h] BYREF
  void (__fastcall **v11)(_QWORD, _QWORD); // [xsp+30h] [xbp-60h]
  _QWORD v12[5]; // [xsp+38h] [xbp-58h] BYREF

  v4 = objc_retain(a3);
  v5 = (void (__fastcall **)(_QWORD, _QWORD))v4;
  if ( v4 )
  {
    v6 = objc_msgSend(v4, "copy");
    v7 = self->_block;
    self->_block = v6;
    objc_release(v7);
    v12[0] = _NSConcreteStackBlock;
    v12[1] = 3254779904LL;
    v12[2] = sub_1000CCE58;
    v12[3] = &unk_100718448;
    v12[4] = self;
    if ( qword_1008015F0 != -1 )
      dispatch_once(&qword_1008015F0, v12);
    if ( +[NSThread isMainThread](&OBJC_CLASS___NSThread, "isMainThread") )
    {
      v8 = objc_retainAutoreleasedReturnValue(-[DLWNetworkStats dictionary:](self->stats, "dictionary:", 1));
      ((void (__fastcall **)(_QWORD, id))v5)[2](v5, v8);
    }
    else
    {
      block[0] = _NSConcreteStackBlock;
      block[1] = 3254779904LL;
      block[2] = sub_1000CCEB0;
      block[3] = &unk_100718418;
      block[4] = self;
      v11 = objc_retain(v5);
      dispatch_async((dispatch_queue_t)&_dispatch_main_q, block);
      v8 = v11;
    }
    objc_release(v8);
    -[DLWNetworkUsageMonitor resume](self, "resume");
  }
  else
  {
    v9 = self->_block;
    self->_block = 0;
    objc_release(v9);
    -[DLWNetworkUsageMonitor suspend](self, "suspend");
  }
  objc_release(v5);
}
