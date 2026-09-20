// -[DLWTcpStream takePendingData] @ 0x100183b60
id __cdecl -[DLWTcpStream takePendingData](DLWTcpStream *self, SEL a2)
{
  NSMutableData *v3; // x20

  v3 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
  -[DLWScriptStream setPendingData:](self, "setPendingData:", 0);
  return objc_autoreleaseReturnValue(v3);
}
