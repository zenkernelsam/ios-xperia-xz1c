// -[DLWLwipSocket startWriteTimeoutIfNeeded] @ 0x1000112e4
void __cdecl -[DLWLwipSocket startWriteTimeoutIfNeeded](DLWLwipSocket *self, SEL a2)
{
  void *v3; // x20
  double v4; // d0
  OS_dispatch_source *v5; // x0
  OS_dispatch_source *writeTimer; // x8
  OS_dispatch_source *v7; // x21
  OS_dispatch_source *v8; // x21
  double v9; // d0
  dispatch_time_t v10; // x0
  void **v11; // [xsp+0h] [xbp-50h] BYREF
  __int64 v12; // [xsp+8h] [xbp-48h]
  __int64 (__fastcall *v13)(); // [xsp+10h] [xbp-40h]
  void *v14; // [xsp+18h] [xbp-38h]
  id v15; // [xsp+20h] [xbp-30h] BYREF
  id location; // [xsp+28h] [xbp-28h] BYREF

  if ( !self->writeTimer && -[NSMutableArray count](self->writeQueue, "count") )
  {
    v3 = objc_retainAutoreleasedReturnValue(-[NSMutableArray firstObject](self->writeQueue, "firstObject"));
    objc_msgSend(v3, "timeout");
    if ( v4 >= 0.0 )
    {
      v5 = (OS_dispatch_source *)dispatch_source_create(
                                   (dispatch_source_type_t)&_dispatch_source_type_timer,
                                   0,
                                   0,
                                   (dispatch_queue_t)self->socketQueue);
      writeTimer = self->writeTimer;
      self->writeTimer = v5;
      objc_release(writeTimer);
      objc_initWeak(&location, self);
      v7 = self->writeTimer;
      v11 = _NSConcreteStackBlock;
      v12 = 3254779904LL;
      v13 = sub_10001143C;
      v14 = &unk_100718478;
      objc_copyWeak(&v15, &location);
      dispatch_source_set_event_handler((dispatch_source_t)v7, &v11);
      v8 = self->writeTimer;
      objc_msgSend(v3, "timeout", v11, v12, v13, v14);
      v10 = dispatch_time(0, (__int64)(v9 * 1000000000.0));
      dispatch_source_set_timer((dispatch_source_t)v8, v10, 0xFFFFFFFFFFFFFFFFLL, 0x5F5E100u);
      dispatch_resume((dispatch_object_t)self->writeTimer);
      objc_destroyWeak(&v15);
      objc_destroyWeak(&location);
    }
    objc_release(v3);
  }
}
