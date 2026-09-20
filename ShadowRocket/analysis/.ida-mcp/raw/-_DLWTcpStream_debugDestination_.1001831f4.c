// -[DLWTcpStream debugDestination] @ 0x1001831f4
id __cdecl -[DLWTcpStream debugDestination](DLWTcpStream *self, SEL a2)
{
  NSString *v3; // x19
  NSString *v4; // x0
  NSString *v5; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
  if ( -[NSString length](v3, "length") )
    v4 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream url](self, "url"));
  else
    v4 = (NSString *)objc_retainAutoreleasedReturnValue(-[DLWScriptStream finalHost](self, "finalHost"));
  v5 = v4;
  objc_release(v3);
  return objc_autoreleaseReturnValue(v5);
}
