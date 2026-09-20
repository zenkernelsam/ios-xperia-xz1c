// -[DLWScriptTimerTask cancelTimer] @ 0x1001c3e50
void __cdecl -[DLWScriptTimerTask cancelTimer](DLWScriptTimerTask *self, SEL a2)
{
  OS_dispatch_source *v3; // x20
  OS_dispatch_source *v4; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptTimerTask timer](self, "timer"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptTimerTask timer](self, "timer"));
    dispatch_source_cancel((dispatch_source_t)v4);
    objc_release(v4);
    -[DLWScriptTimerTask setTimer:](self, "setTimer:", 0);
  }
}
