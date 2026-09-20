// -[DLWScriptItem invalidate] @ 0x100007548
void __cdecl -[DLWScriptItem invalidate](DLWScriptItem *self, SEL a2)
{
  DLWScriptMessage *v3; // x20
  DLWScriptMessage *v4; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem message](self, "message"));
  objc_release(v3);
  if ( v3 )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptItem message](self, "message"));
    -[DLWScriptMessage invalidate](v4, "invalidate");
    objc_release(v4);
    -[DLWScriptItem setMessage:](self, "setMessage:", 0);
  }
}
