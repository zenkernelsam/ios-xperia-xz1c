// -[DLWSudokuBackend sendWebSocketUpgradeRequest] @ 0x1001120f0 size=0x108
bool __cdecl -[DLWSudokuBackend sendWebSocketUpgradeRequest](DLWSudokuBackend *self, SEL a2)
{
  id v3; // x19
  id v4; // x21
  bool v5; // w22
  DLWBackendDelegate *v6; // x20
  _OWORD v8[2]; // [xsp+0h] [xbp-40h] BYREF

  memset(v8, 0, sizeof(v8));
  if ( (unsigned int)wa_sudoku_client_start(self->_client, v8) )
  {
    v3 = objc_retainAutoreleasedReturnValue((id)sub_1001121F8(v8));
    v4 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend webSocketRequestWithEarlyData:](self, "webSocketRequestWithEarlyData:", v3));
    if ( objc_msgSend(v4, "length") )
    {
      -[DLWSudokuBackend setSudokuState:](
        self,
        "setSudokuState:",
        -[DLWSudokuBackend sudokuState](self, "sudokuState") | 2);
      v5 = 1;
      -[DLWSudokuBackend setHttpRequestSent:](self, "setHttpRequestSent:", 1);
      v6 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
      -[DLWBackendDelegate writeProxyWithData:startWriting:](v6, "writeProxyWithData:startWriting:", v4, 0);
      objc_release(v6);
    }
    else
    {
      v5 = -[DLWSudokuBackend markFailed](self, "markFailed");
    }
    objc_release(v4);
    objc_release(v3);
  }
  else
  {
    sudoku_buf_free(v8);
    return -[DLWSudokuBackend markFailed](self, "markFailed");
  }
  return v5;
}