// -[DLWSudokuBackend sendSessionIntent] @ 0x10011255c size=0x20c
bool __cdecl -[DLWSudokuBackend sendSessionIntent](DLWSudokuBackend *self, SEL a2)
{
  unsigned __int64 v3; // x0
  unsigned int v4; // w9
  __int64 v5; // x21
  id v6; // x19
  wa_sudoku_client_s *client; // x22
  void *v8; // x23
  void *v9; // x0
  __int64 v10; // x5
  __int64 v11; // x6
  __int64 v12; // x7
  id v13; // x22
  id v14; // x21
  DLWBackendDelegate *v15; // x22
  DLWLogger *v16; // x22
  DLWServer *v17; // x23
  NSString *v18; // x24
  bool v19; // w20
  __int128 v21; // [xsp+0h] [xbp-60h]
  __int128 v22[2]; // [xsp+10h] [xbp-50h] BYREF

  memset(v22, 0, sizeof(v22));
  v3 = -[DLWSudokuBackend effectiveMode](self, "effectiveMode");
  if ( v3 )
  {
    if ( v3 == 1 )
      v4 = 17;
    else
      v4 = 0;
    if ( v3 == 2 )
      v5 = 18;
    else
      v5 = v4;
    v6 = 0;
  }
  else
  {
    v6 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend encodedTargetAddress](self, "encodedTargetAddress"));
    if ( !objc_msgSend(v6, "length") )
      goto LABEL_16;
    v5 = 16;
  }
  client = self->_client;
  v8 = objc_msgSend(objc_retainAutorelease(v6), "bytes");
  v9 = objc_msgSend(v6, "length");
  if ( !wa_sudoku_client_build_intent(
          (__int64)client,
          v5,
          (__int64)v8,
          (__int64)v9,
          (__int64)v22,
          v10,
          v11,
          v12,
          v21,
          v22[0]) )
  {
LABEL_16:
    sudoku_buf_free(v22);
    v19 = -[DLWSudokuBackend markFailed](self, "markFailed");
    goto LABEL_19;
  }
  v13 = objc_retainAutoreleasedReturnValue((id)sub_1001121F8(v22));
  v14 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend wrapHTTPPayload:](self, "wrapHTTPPayload:", v13));
  objc_release(v13);
  if ( objc_msgSend(v14, "length") )
  {
    -[DLWSudokuBackend setSudokuState:](
      self,
      "setSudokuState:",
      -[DLWSudokuBackend sudokuState](self, "sudokuState") | 8);
    v15 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
    -[DLWBackendDelegate writeProxyWithData:startWriting:](v15, "writeProxyWithData:startWriting:", v14, 0);
    objc_release(v15);
    if ( byte_100804E10 == 1 )
    {
      v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v17 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v18 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v17, "uuid"));
      -[DLWLogger log:format:](
        v16,
        "log:format:",
        3,
        CFSTR("backend sudoku <%@> started mode => %lu"),
        v18,
        -[DLWSudokuBackend effectiveMode](self, "effectiveMode"));
      objc_release(v18);
      objc_release(v17);
      objc_release(v16);
    }
    v19 = 1;
  }
  else
  {
    v19 = -[DLWSudokuBackend markFailed](self, "markFailed");
  }
  objc_release(v14);
LABEL_19:
  objc_release(v6);
  return v19;
}