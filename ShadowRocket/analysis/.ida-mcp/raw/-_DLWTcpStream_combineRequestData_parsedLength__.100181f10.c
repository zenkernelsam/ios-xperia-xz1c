// -[DLWTcpStream combineRequestData:parsedLength:] @ 0x100181f10
id __cdecl -[DLWTcpStream combineRequestData:parsedLength:](DLWTcpStream *self, SEL a2, id a3, unsigned __int64 a4)
{
  id v6; // x19
  void *v7; // x24
  NSMutableData *v8; // x22
  NSUInteger v9; // x23
  NSMutableData *v10; // x21
  NSData *v11; // x0
  NSData *v12; // x22

  v6 = objc_retain(a3);
  v7 = objc_msgSend(v6, "length");
  v8 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
  v9 = -[NSMutableData length](v8, "length");
  if ( v7 == (void *)a4 )
  {
    objc_release(v8);
    if ( v9 )
    {
      v10 = objc_retainAutoreleasedReturnValue(-[DLWScriptStream pendingData](self, "pendingData"));
      -[NSMutableData appendData:](v10, "appendData:", v6);
      objc_release(v10);
      v11 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWTcpStream takePendingData](self, "takePendingData"));
    }
    else
    {
      v11 = (NSData *)objc_retain(v6);
    }
    v12 = v11;
  }
  else
  {
    objc_release(v8);
    if ( v9 )
    {
      v12 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWTcpStream takePendingData](self, "takePendingData"));
      -[NSData appendBytes:length:](v12, "appendBytes:length:", objc_msgSend(objc_retainAutorelease(v6), "bytes"), a4);
    }
    else
    {
      v12 = objc_retainAutoreleasedReturnValue(
              +[NSData dataWithBytes:length:](
                &OBJC_CLASS___NSData,
                "dataWithBytes:length:",
                objc_msgSend(objc_retainAutorelease(v6), "bytes"),
                a4));
    }
    -[DLWScriptStream appendPendingBytes:length:](
      self,
      "appendPendingBytes:length:",
      (char *)objc_msgSend(objc_retainAutorelease(v6), "bytes") + a4,
      (char *)objc_msgSend(v6, "length") - a4);
  }
  objc_release(v6);
  return objc_autoreleaseReturnValue(v12);
}
