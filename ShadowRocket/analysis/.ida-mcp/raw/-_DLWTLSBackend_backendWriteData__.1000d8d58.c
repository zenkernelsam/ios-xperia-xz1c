// -[DLWTLSBackend backendWriteData:] @ 0x1000d8d58 size=0xec
id __cdecl -[DLWTLSBackend backendWriteData:](DLWTLSBackend *self, SEL a2, id a3)
{
  id v4; // x19
  id v5; // x20
  NSMutableData *v6; // x21
  NSMutableData *v7; // x20
  NSMutableData *v8; // x0
  NSMutableData *v9; // x21

  v4 = objc_retain(a3);
  if ( !self->ossl )
  {
LABEL_10:
    v5 = 0;
    goto LABEL_11;
  }
  if ( !-[DLWTLSBackend handshaked](self, "handshaked") )
    -[DLWTLSBackend backendHandshake](self, "backendHandshake");
  if ( !-[DLWTLSBackend handshaked](self, "handshaked") )
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWTLSBackend earlyData](self, "earlyData"));
    objc_release(v6);
    if ( v6 )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWTLSBackend earlyData](self, "earlyData"));
      -[NSMutableData appendData:](v7, "appendData:", v4);
      v8 = v7;
    }
    else
    {
      v9 = (NSMutableData *)objc_msgSend(v4, "mutableCopy");
      -[DLWTLSBackend setEarlyData:](self, "setEarlyData:", v9);
      v8 = v9;
    }
    objc_release(v8);
    goto LABEL_10;
  }
  v5 = objc_retainAutoreleasedReturnValue(-[DLWTLSBackend tlsWriteData:](self, "tlsWriteData:", v4));
LABEL_11:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v5);
}