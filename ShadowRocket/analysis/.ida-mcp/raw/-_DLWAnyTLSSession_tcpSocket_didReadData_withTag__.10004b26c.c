// -[DLWAnyTLSSession tcpSocket:didReadData:withTag:] @ 0x10004b26c size=0xf4
void __cdecl -[DLWAnyTLSSession tcpSocket:didReadData:withTag:](
        DLWAnyTLSSession *self,
        SEL a2,
        id a3,
        id a4,
        signed __int64 a5)
{
  id v8; // x19
  id v9; // x22
  DLWNetworkUsage *v10; // x23
  void *v11; // x24

  v8 = objc_retain(a3);
  v9 = objc_retain(objc_retainAutorelease(a4));
  -[DLWAnyTLSSession parseFrameWithBuffer:length:](
    self,
    "parseFrameWithBuffer:length:",
    objc_msgSend(v9, "bytes"),
    objc_msgSend(v9, "length"));
  v10 = objc_retainAutoreleasedReturnValue(+[DLWNetworkUsage sharedInstance](&OBJC_CLASS___DLWNetworkUsage, "sharedInstance"));
  v11 = objc_msgSend(v9, "length");
  objc_release(v9);
  -[DLWNetworkUsage proxyInBytes:](v10, "proxyInBytes:", v11);
  objc_release(v10);
  if ( (self->flags & 0x40) != 0 )
    -[DLWAnyTLSSession closeWithReason:](self, "closeWithReason:", CFSTR("invalid command"));
  else
    objc_msgSend(v8, "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:", 0, 0, 4096, a5 + 1, -1.0);
  objc_release(v8);
}