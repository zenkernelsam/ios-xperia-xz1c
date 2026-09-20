// -[DLWDispatchTimer startAtForever] @ 0x1001d9384
void __cdecl -[DLWDispatchTimer startAtForever](DLWDispatchTimer *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  OS_dispatch_source *v4; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDispatchTimer timer](self, "timer"));
  objc_release(v3);
  if ( v3 )
  {
    self->_start = -1;
    v4 = objc_retainAutoreleasedReturnValue(-[DLWDispatchTimer timer](self, "timer"));
    dispatch_source_set_timer((dispatch_source_t)v4, 0xFFFFFFFFFFFFFFFFLL, 0xFFFFFFFFFFFFFFFFLL, 0);
    objc_release(v4);
  }
}
