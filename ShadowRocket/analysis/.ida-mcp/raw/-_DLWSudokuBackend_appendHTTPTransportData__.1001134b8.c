// -[DLWSudokuBackend appendHTTPTransportData:] @ 0x1001134b8 size=0x124
void __cdecl -[DLWSudokuBackend appendHTTPTransportData:](DLWSudokuBackend *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableData *v5; // x21
  NSMutableData *v6; // x21
  NSMutableData *v7; // x21
  NSMutableData *v8; // x21
  NSMutableData *v9; // x0
  NSMutableData *v10; // x20

  v4 = objc_retain(a3);
  if ( objc_msgSend(v4, "length") )
  {
    v5 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend httpPayloadIncoming](self, "httpPayloadIncoming"));
    objc_release(v5);
    if ( !v5 )
    {
      v6 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", 4096));
      -[DLWSudokuBackend setHttpPayloadIncoming:](self, "setHttpPayloadIncoming:", v6);
      objc_release(v6);
    }
    if ( !-[DLWSudokuBackend httpTransportReady](self, "httpTransportReady") )
    {
      v7 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend httpResponseIncoming](self, "httpResponseIncoming"));
      objc_release(v7);
      if ( !v7 )
      {
        v8 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", 4096));
        -[DLWSudokuBackend setHttpResponseIncoming:](self, "setHttpResponseIncoming:", v8);
        objc_release(v8);
      }
    }
    if ( -[DLWSudokuBackend httpTransportReady](self, "httpTransportReady") )
      v9 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend httpPayloadIncoming](self, "httpPayloadIncoming"));
    else
      v9 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend httpResponseIncoming](self, "httpResponseIncoming"));
    v10 = v9;
    -[NSMutableData appendData:](v9, "appendData:", v4);
    objc_release(v10);
  }
  objc_release(v4);
}