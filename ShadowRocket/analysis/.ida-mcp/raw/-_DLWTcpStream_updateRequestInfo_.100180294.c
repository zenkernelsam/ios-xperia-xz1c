// -[DLWTcpStream updateRequestInfo] @ 0x100180294
void __cdecl -[DLWTcpStream updateRequestInfo](DLWTcpStream *self, SEL a2)
{
  NSString *v3; // x20
  NSString *v4; // x20

  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFFFFFFFD);
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFFFFFFFB);
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x800000);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
  -[DLWScriptStream setLastUrl:](self, "setLastUrl:", v3);
  objc_release(v3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
  -[DLWScriptStream setLastHost:](self, "setLastHost:", v4);
  objc_release(v4);
  -[DLWScriptStream setLastPort:](self, "setLastPort:", -[DLWScriptStream port](self, "port"));
}
