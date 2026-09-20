// -[DLWTcpStream writeLocalWithEarlyData:] @ 0x100185570
void __cdecl -[DLWTcpStream writeLocalWithEarlyData:](DLWTcpStream *self, SEL a2, id a3)
{
  id v4; // x20
  DLWHTTPParser *v5; // x21

  v4 = objc_retain(a3);
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 8);
  -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") | 0x40);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream httpParser](self, "httpParser"));
  -[DLWHTTPParser setType:](v5, "setType:", 2);
  objc_release(v5);
  -[DLWTcpStream updateRequestInfo](self, "updateRequestInfo");
  -[DLWTcpStream writeLocalWithData:](self, "writeLocalWithData:", v4);
  objc_release(v4);
}
