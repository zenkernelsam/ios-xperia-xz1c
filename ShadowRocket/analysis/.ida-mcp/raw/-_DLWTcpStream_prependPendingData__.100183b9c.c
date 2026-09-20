// -[DLWTcpStream prependPendingData:] @ 0x100183b9c
void __cdecl -[DLWTcpStream prependPendingData:](DLWTcpStream *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableData *v5; // x21
  NSMutableData *v6; // x21

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
  objc_release(v5);
  if ( v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
    -[NSMutableData prependData:](v6, "prependData:", v4);
  }
  else
  {
    v6 = (NSMutableData *)objc_msgSend(v4, "mutableCopy");
    -[DLWScriptStream setPendingData:](self, "setPendingData:", v6);
  }
  objc_release(v6);
  objc_release(v4);
}
