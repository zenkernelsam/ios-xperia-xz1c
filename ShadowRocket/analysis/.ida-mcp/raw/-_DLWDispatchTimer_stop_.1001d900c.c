// -[DLWDispatchTimer stop] @ 0x1001d900c
void __cdecl -[DLWDispatchTimer stop](DLWDispatchTimer *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  OS_dispatch_source *v4; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWDispatchTimer timer](self, "timer"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWDispatchTimer timer](self, "timer"));
    dispatch_source_cancel((dispatch_source_t)v4);
    objc_release(v4);
    -[DLWDispatchTimer resume](self, "resume");
    -[DLWDispatchTimer setTimer:](self, "setTimer:", 0);
    -[DLWDispatchTimer setEventHandler:](self, "setEventHandler:", 0);
  }
}
