// -[DLWDispatchTimer startAfter:] @ 0x1001d94e4
void __cdecl -[DLWDispatchTimer startAfter:](DLWDispatchTimer *self, SEL a2, unsigned __int64 a3)
{
  OS_dispatch_source *v5; // x21
  OS_dispatch_source *v6; // x20

  v5 = objc_retainAutoreleasedReturnValue(-[DLWDispatchTimer timer](self, "timer"));
  objc_release(v5);
  if ( v5 )
  {
    self->_start = dispatch_time(0, a3);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDispatchTimer timer](self, "timer"));
    dispatch_source_set_timer((dispatch_source_t)v6, self->_start, 0xFFFFFFFFFFFFFFFFLL, 0x989680u);
    objc_release(v6);
  }
}
