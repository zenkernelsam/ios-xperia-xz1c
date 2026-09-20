// -[DLWTestStream cancelTimer] @ 0x100051e5c
void __cdecl -[DLWTestStream cancelTimer](DLWTestStream *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  OS_dispatch_source *v4; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWTestStream timer](self, "timer"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWTestStream timer](self, "timer"));
    dispatch_source_cancel((dispatch_source_t)v4);
    objc_release(v4);
    -[DLWTestStream setTimer:](self, "setTimer:", 0);
  }
}
