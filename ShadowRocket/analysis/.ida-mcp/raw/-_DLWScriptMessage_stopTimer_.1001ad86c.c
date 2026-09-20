// -[DLWScriptMessage stopTimer] @ 0x1001ad86c
void __cdecl -[DLWScriptMessage stopTimer](DLWScriptMessage *self, SEL a2)
{
  OS_dispatch_source *v3; // x19

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptMessage timer](self, "timer"));
  -[DLWScriptMessage setTimer:](self, "setTimer:", 0);
  if ( v3 )
  {
    dispatch_source_set_event_handler((dispatch_source_t)v3, 0);
    dispatch_source_cancel((dispatch_source_t)v3);
  }
  objc_release(v3);
}
