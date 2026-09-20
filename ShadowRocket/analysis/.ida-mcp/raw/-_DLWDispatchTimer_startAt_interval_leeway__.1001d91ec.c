// -[DLWDispatchTimer startAt:interval:leeway:] @ 0x1001d91ec
void __cdecl -[DLWDispatchTimer startAt:interval:leeway:](
        DLWDispatchTimer *self,
        SEL a2,
        unsigned __int64 a3,
        unsigned __int64 a4,
        unsigned __int64 a5)
{
  OS_dispatch_source *v9; // x23
  OS_dispatch_source *v10; // x22

  v9 = objc_retainAutoreleasedReturnValue(-[DLWDispatchTimer timer](self, "timer"));
  objc_release(v9);
  if ( v9 )
  {
    self->_start = a3;
    v10 = objc_retainAutoreleasedReturnValue(-[DLWDispatchTimer timer](self, "timer"));
    dispatch_source_set_timer((dispatch_source_t)v10, a3, a4, a5);
    objc_release(v10);
  }
}
