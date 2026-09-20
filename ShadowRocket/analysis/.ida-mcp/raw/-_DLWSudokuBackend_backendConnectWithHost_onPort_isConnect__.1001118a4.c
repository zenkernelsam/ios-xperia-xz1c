// -[DLWSudokuBackend backendConnectWithHost:onPort:isConnect:] @ 0x1001118a4 size=0x354
// local variable allocation has failed, the output may be wrong!
bool __cdecl -[DLWSudokuBackend backendConnectWithHost:onPort:isConnect:](
        DLWSudokuBackend *self,
        SEL a2,
        id a3,
        unsigned __int16 a4,
        bool a5)
{
  _BOOL8 v5; // x20
  __int64 v6; // x21
  id v8; // x22
  DLWServer *v9; // x20
  id v10; // x21
  DLWSudokuConfig *v11; // x20
  DLWSudokuConfig *v12; // x21
  DLWSudokuConfig *v13; // x20
  DLWSudokuConfig *v14; // x21
  unsigned __int8 v15; // w22
  NSMutableData *v16; // x20
  DLWSudokuConfig *v17; // x20
  DLWSudokuConfig *v18; // x21
  unsigned __int8 v19; // w22
  DLWServer *v20; // x21
  NSString *v21; // x22
  DLWSudokuConfig *v22; // x20
  DLWSudokuConfig *v23; // x21
  DLWServer *v24; // x22
  NSString *v25; // x23
  bool v26; // w19

  v5 = a5;
  v6 = a4;
  v8 = objc_retain(a3);
  -[DLWSudokuBackend resetConnectionState](self, "resetConnectionState");
  -[DLWBackend setHost:](self, "setHost:", v8);
  objc_release(v8);
  -[DLWBackend setPort:](self, "setPort:", v6);
  -[DLWBackend setIsConnect:](self, "setIsConnect:", v5);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v10 = objc_retainAutoreleasedReturnValue(-[DLWServer sudoku_config](v9, "sudoku_config"));
  -[DLWSudokuBackend setConfig:](self, "setConfig:", v10);
  objc_release(v10);
  objc_release(v9);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
  if ( -[DLWSudokuConfig httpMaskEnabled](v11, "httpMaskEnabled") )
  {
    v12 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
    -[DLWSudokuBackend setHttpTransportReady:](
      self,
      "setHttpTransportReady:",
      -[DLWSudokuConfig httpMaskMode](v12, "httpMaskMode") == 0);
    objc_release(v12);
  }
  else
  {
    -[DLWSudokuBackend setHttpTransportReady:](self, "setHttpTransportReady:", 1);
  }
  objc_release(v11);
  if ( !-[DLWSudokuBackend usesMuxAdapter](self, "usesMuxAdapter") )
  {
    v13 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
    if ( -[DLWSudokuConfig httpMaskEnabled](v13, "httpMaskEnabled") )
    {
      v14 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
      if ( -[DLWSudokuConfig validHTTPMask](v14, "validHTTPMask") )
      {
        v15 = -[DLWSudokuBackend httpTransportReady](self, "httpTransportReady");
        objc_release(v14);
        objc_release(v13);
        if ( (v15 & 1) != 0 )
          goto LABEL_11;
        v16 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", 4096));
        -[DLWSudokuBackend setHttpResponseIncoming:](self, "setHttpResponseIncoming:", v16);
        objc_release(v16);
        v13 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", 4096));
        -[DLWSudokuBackend setHttpPayloadIncoming:](self, "setHttpPayloadIncoming:", v13);
      }
      else
      {
        objc_release(v14);
      }
    }
    objc_release(v13);
  }
LABEL_11:
  v17 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
  if ( !-[DLWSudokuConfig httpMaskEnabled](v17, "httpMaskEnabled") )
  {
LABEL_15:
    objc_release(v17);
    goto LABEL_16;
  }
  v18 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
  v19 = -[DLWSudokuConfig validHTTPMask](v18, "validHTTPMask");
  objc_release(v18);
  objc_release(v17);
  if ( (v19 & 1) == 0 && byte_100804E10 == 1 )
  {
    v17 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
    v20 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
    v21 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v20, "uuid"));
    -[DLWSudokuConfig log:format:](
      v17,
      "log:format:",
      0,
      CFSTR("backend sudoku <%@> HTTP mask configuration is invalid or requires split tunnel transport"),
      v21);
    objc_release(v21);
    objc_release(v20);
    goto LABEL_15;
  }
LABEL_16:
  v22 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
  if ( -[DLWSudokuConfig validMethod](v22, "validMethod") )
  {
    v23 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
    if ( -[DLWSudokuConfig validHTTPMask](v23, "validHTTPMask") )
    {
      v24 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v25 = objc_retainAutoreleasedReturnValue(-[DLWServer password](v24, "password"));
      v26 = -[NSString length](v25, "length") != 0;
      objc_release(v25);
      objc_release(v24);
    }
    else
    {
      v26 = 0;
    }
    objc_release(v23);
  }
  else
  {
    v26 = 0;
  }
  objc_release(v22);
  return v26;
}