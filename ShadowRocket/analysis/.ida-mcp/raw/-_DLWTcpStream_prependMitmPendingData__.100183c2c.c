// -[DLWTcpStream prependMitmPendingData:] @ 0x100183c2c
void __cdecl -[DLWTcpStream prependMitmPendingData:](DLWTcpStream *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableData *v5; // x21
  NSMutableData *v6; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream mitmPendingData](self, "mitmPendingData"));
  objc_release(v5);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream mitmPendingData](self, "mitmPendingData"));
    -[NSMutableData prependData:](v6, "prependData:", v4);
  }
  else
  {
    v6 = (NSMutableData *)objc_msgSend(v4, "mutableCopy");
    -[DLWScriptStream setMitmPendingData:](self, "setMitmPendingData:", v6);
  }
  objc_release(v6);
  objc_release(v4);
}
