// -[DLWTLSBackend tlsWriteData:] @ 0x1000d8ca0 size=0xb8
id __cdecl -[DLWTLSBackend tlsWriteData:](DLWTLSBackend *self, SEL a2, id a3)
{
  id v4; // x19
  unsigned __int64 v5; // x23
  ssl_st *var0; // x22
  int v7; // w0
  id v8; // x20

  v4 = objc_retain(a3);
  v5 = 0;
  while ( v5 < (unsigned __int64)objc_msgSend(v4, "length") )
  {
    objc_msgSend(objc_retainAutorelease(v4), "bytes");
    var0 = self->ossl->var0;
    objc_msgSend(v4, "length");
    v7 = sub_10035C748(var0);
    v5 += (unsigned int)v7;
    if ( v7 <= 0 )
    {
      v8 = 0;
      goto LABEL_6;
    }
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWTLSBackend drainWriteBIO](self, "drainWriteBIO"));
LABEL_6:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v8);
}