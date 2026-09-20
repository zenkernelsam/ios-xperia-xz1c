// -[DLWDispatchTimer feed] @ 0x1001d9088
void __cdecl -[DLWDispatchTimer feed](DLWDispatchTimer *self, SEL a2)
{
  OS_dispatch_queue *v3; // x19
  _QWORD v4[4]; // [xsp+0h] [xbp-40h] BYREF
  id v5; // [xsp+20h] [xbp-20h] BYREF
  id location; // [xsp+28h] [xbp-18h] BYREF

  if ( self->_start == -1 || dispatch_time(0, 0) >= self->_start )
  {
    objc_initWeak(&location, self);
    v3 = objc_retainAutoreleasedReturnValue(-[DLWDispatchTimer queue](self, "queue"));
    v4[0] = _NSConcreteStackBlock;
    v4[1] = 3254779904LL;
    v4[2] = sub_1001D9164;
    v4[3] = &unk_100718478;
    objc_copyWeak(&v5, &location);
    dispatch_async((dispatch_queue_t)v3, v4);
    objc_release(v3);
    objc_destroyWeak(&v5);
    objc_destroyWeak(&location);
  }
}
