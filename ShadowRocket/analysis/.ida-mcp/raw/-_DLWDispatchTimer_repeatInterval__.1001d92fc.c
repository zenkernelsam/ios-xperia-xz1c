// -[DLWDispatchTimer repeatInterval:] @ 0x1001d92fc
void __cdecl -[DLWDispatchTimer repeatInterval:](DLWDispatchTimer *self, SEL a2, unsigned __int64 a3)
{
  OS_dispatch_source *v5; // x21
  OS_dispatch_source *v6; // x21

  v5 = objc_retainAutoreleasedReturnValue(-[DLWDispatchTimer timer](self, "timer"));
  objc_release(v5);
  if ( v5 )
  {
    self->_start = dispatch_time(0, a3);
    v6 = objc_retainAutoreleasedReturnValue(-[DLWDispatchTimer timer](self, "timer"));
    dispatch_source_set_timer((dispatch_source_t)v6, self->_start, a3, a3);
    objc_release(v6);
  }
}
