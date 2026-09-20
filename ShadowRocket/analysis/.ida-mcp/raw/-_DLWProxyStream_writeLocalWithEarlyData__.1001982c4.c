// -[DLWProxyStream writeLocalWithEarlyData:] @ 0x1001982c4
void __cdecl -[DLWProxyStream writeLocalWithEarlyData:](DLWProxyStream *self, SEL a2, id a3)
{
  id v4; // x20
  NSString *v5; // x21
  NSString *v6; // x21
  DLWHTTPParser *v7; // x21

  v4 = objc_retain(a3);
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x40);
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 8);
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFFFFFFFD);
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFFFFFFFB);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream host](self, "host"));
  -[DLWScriptStream setLastHost:](self, "setLastHost:", v5);
  objc_release(v5);
  v6 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
  -[DLWScriptStream setLastUrl:](self, "setLastUrl:", v6);
  objc_release(v6);
  -[DLWScriptStream setLastPort:](self, "setLastPort:", -[DLWScriptStream port](self, "port"));
  v7 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
  -[DLWHTTPParser setType:](v7, "setType:", 2);
  objc_release(v7);
  -[DLWProxyStream writeLocalWithData:](self, "writeLocalWithData:", v4);
  objc_release(v4);
}
