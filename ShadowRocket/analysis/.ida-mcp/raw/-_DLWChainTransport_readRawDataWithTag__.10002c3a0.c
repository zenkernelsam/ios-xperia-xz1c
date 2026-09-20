// -[DLWChainTransport readRawDataWithTag:] @ 0x10002c3a0
void __cdecl -[DLWChainTransport readRawDataWithTag:](DLWChainTransport *self, SEL a2, signed __int64 a3)
{
  DLWBackend *v5; // x0
  DLWBackend *v6; // x21
  DLWBackend *v7; // x22
  char v8; // w23
  DLWBackend *v9; // x22
  void *v10; // x21
  id v11; // x20

  if ( !-[DLWChainTransport reading](self, "reading") && -[DLWChainTransport isActive](self, "isActive") )
  {
    -[DLWChainTransport setReading:](self, "setReading:", 1);
    v5 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
    if ( !v5 )
      goto LABEL_8;
    v6 = v5;
    v7 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
    v8 = objc_opt_respondsToSelector(v7, "backendNextReadLength");
    objc_release(v7);
    objc_release(v6);
    if ( (v8 & 1) == 0 )
      goto LABEL_8;
    v9 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport backend](self, "backend"));
    v10 = -[DLWBackend backendNextReadLength](v9, "backendNextReadLength");
    objc_release(v9);
    if ( v10 )
    {
      v11 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport socket](self, "socket"));
      objc_msgSend(v11, "readDataToLength:withTimeout:buffer:bufferOffset:tag:", v10, 0, 0, a3, -1.0);
    }
    else
    {
LABEL_8:
      v11 = objc_retainAutoreleasedReturnValue(-[DLWChainTransport socket](self, "socket"));
      objc_msgSend(v11, "readDataWithTimeout:buffer:bufferOffset:maxLength:tag:", 0, 0, 4096, a3, -1.0);
    }
    objc_release(v11);
  }
}
