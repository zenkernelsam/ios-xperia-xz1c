// -[DLWTcpStream enqueueSocketWriteWithData:] @ 0x100184090
void __cdecl -[DLWTcpStream enqueueSocketWriteWithData:](DLWTcpStream *self, SEL a2, id a3)
{
  id v4; // x19
  DLWChainSocket *v5; // x0
  DLWChainSocket *v6; // x21
  int v7; // w22
  __int64 v8; // x21
  unsigned __int64 v9; // x21
  DLWChainSocket *v10; // x20

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
    if ( v5 )
    {
      v6 = v5;
      v7 = (unsigned __int16)-[DLWBaseStream flags](self, "flags") & 0x180;
      objc_release(v6);
      if ( !v7 )
      {
        if ( (unsigned __int64)objc_msgSend(v4, "length") >> 32
          || (-[DLWTcpStream writeGeneration](self, "writeGeneration") & 0x80000000) != 0 )
        {
          -[DLWTcpStream close](self, "close");
        }
        else
        {
          v8 = -[DLWTcpStream writeGeneration](self, "writeGeneration");
          v9 = (unsigned __int64)objc_msgSend(v4, "length") | (v8 << 32);
          -[DLWTcpStream setPendingLength:](
            self,
            "setPendingLength:",
            (char *)objc_msgSend(v4, "length") + -[DLWTcpStream pendingLength](self, "pendingLength"));
          -[DLWBaseStream setFlags:](self, "setFlags:", -[DLWBaseStream flags](self, "flags") & 0xFFFFFFBF);
          v10 = objc_retainAutoreleasedReturnValue(-[DLWBaseStream remote](self, "remote"));
          -[DLWChainSocket writeData:withTimeout:tag:](v10, "writeData:withTimeout:tag:", v4, v9, -1.0);
          objc_release(v10);
        }
      }
    }
  }
  objc_release(v4);
}
