// -[DLWSudokuBackend backendHandshake] @ 0x100112768 size=0x120
bool __cdecl -[DLWSudokuBackend backendHandshake](DLWSudokuBackend *self, SEL a2)
{
  DLWSudokuConfig *v3; // x20
  DLWSudokuConfig *v4; // x21
  unsigned __int8 v5; // w22
  _BOOL4 v6; // w0

  if ( ((unsigned int)-[DLWSudokuBackend sudokuState](self, "sudokuState") & 8) != 0 )
  {
    LOBYTE(v6) = 1;
    return v6;
  }
  if ( !-[DLWSudokuBackend usesMuxAdapter](self, "usesMuxAdapter") )
  {
    v6 = -[DLWSudokuBackend setupClient](self, "setupClient");
    if ( !v6 )
      return v6;
    v3 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
    if ( -[DLWSudokuConfig httpMaskEnabled](v3, "httpMaskEnabled") )
    {
      v4 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
      if ( -[DLWSudokuConfig httpMaskMode](v4, "httpMaskMode") == 1 )
      {
        v5 = -[DLWSudokuBackend httpTransportReady](self, "httpTransportReady");
        objc_release(v4);
        objc_release(v3);
        if ( (v5 & 1) == 0 )
        {
          if ( !-[DLWSudokuBackend httpRequestSent](self, "httpRequestSent") )
            -[DLWSudokuBackend sendWebSocketUpgradeRequest](self, "sendWebSocketUpgradeRequest");
LABEL_17:
          LOBYTE(v6) = 0;
          return v6;
        }
LABEL_14:
        if ( ((unsigned int)-[DLWSudokuBackend sudokuState](self, "sudokuState") & 2) != 0 )
        {
          if ( ((unsigned int)-[DLWSudokuBackend sudokuState](self, "sudokuState") & 4) != 0 )
          {
            LOBYTE(v6) = -[DLWSudokuBackend sendSessionIntent](self, "sendSessionIntent");
            return v6;
          }
        }
        else
        {
          -[DLWSudokuBackend sendClientHello](self, "sendClientHello");
        }
        goto LABEL_17;
      }
      objc_release(v4);
    }
    objc_release(v3);
    goto LABEL_14;
  }
  LOBYTE(v6) = -[DLWSudokuBackend sendNativeMuxTarget](self, "sendNativeMuxTarget");
  return v6;
}