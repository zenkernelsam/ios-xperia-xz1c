// -[DLWScriptStream isIPDestination] @ 0x10011a774
bool __cdecl -[DLWScriptStream isIPDestination](DLWScriptStream *self, SEL a2)
{
  NSString *v3; // x19
  NSString *v4; // x21
  unsigned int v5; // w20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream destination](self, "destination"));
  if ( -[NSString length](v3, "length") )
  {
    v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream destination](self, "destination"));
    v5 = !-[NSString isFakeIp](v4, "isFakeIp");
    objc_release(v4);
  }
  else
  {
    LOBYTE(v5) = 0;
  }
  objc_release(v3);
  return v5;
}
