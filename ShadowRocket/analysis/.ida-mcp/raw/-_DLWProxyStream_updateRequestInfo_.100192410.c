// -[DLWProxyStream updateRequestInfo] @ 0x100192410
void __cdecl -[DLWProxyStream updateRequestInfo](DLWProxyStream *self, SEL a2)
{
  NSString *v3; // x20
  NSString *v4; // x20

  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFFFFFFBF);
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFEFFFFFF);
  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
  -[DLWScriptStream setLastHost:](self, "setLastHost:", v3);
  objc_release(v3);
  v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
  -[DLWScriptStream setLastUrl:](self, "setLastUrl:", v4);
  objc_release(v4);
  -[DLWScriptStream setLastPort:](self, "setLastPort:", -[DLWScriptStream port](self, "port"));
}
