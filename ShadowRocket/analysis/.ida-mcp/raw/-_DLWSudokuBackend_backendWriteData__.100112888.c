// -[DLWSudokuBackend backendWriteData:] @ 0x100112888 size=0x218
id __cdecl -[DLWSudokuBackend backendWriteData:](DLWSudokuBackend *self, SEL a2, id a3)
{
  id v4; // x19
  NSData *v5; // x0
  NSData *v6; // x21
  void *v7; // x22
  void *v8; // x23
  id v9; // x21
  void *v10; // x22
  void *v11; // x23
  void *v12; // x24
  void *v13; // x0
  __int64 v14; // x5
  __int64 v15; // x6
  __int64 v16; // x7
  int v17; // w21
  id v18; // x22
  __int128 v20; // [xsp+0h] [xbp-70h] BYREF
  __int128 v21; // [xsp+10h] [xbp-60h]
  __int128 v22; // [xsp+20h] [xbp-50h] BYREF
  __int128 v23; // [xsp+30h] [xbp-40h]

  v4 = objc_retain(a3);
  if ( -[DLWSudokuBackend usesMuxAdapter](self, "usesMuxAdapter") )
  {
    v5 = (NSData *)objc_retain(v4);
LABEL_15:
    v6 = v5;
    goto LABEL_16;
  }
  if ( !objc_msgSend(v4, "length") || ((unsigned int)-[DLWSudokuBackend sudokuState](self, "sudokuState") & 8) == 0 )
  {
    if ( !objc_msgSend(v4, "length") )
    {
      v5 = objc_retainAutoreleasedReturnValue(+[NSData data](&OBJC_CLASS___NSData, "data"));
      goto LABEL_15;
    }
    goto LABEL_6;
  }
  v7 = objc_msgSend(objc_retainAutorelease(v4), "bytes");
  v8 = objc_msgSend(v4, "length");
  v22 = 0u;
  v23 = 0u;
  if ( (void *)-[DLWSudokuBackend effectiveMode](self, "effectiveMode") != (void *)2 )
  {
LABEL_11:
    v20 = 0u;
    v21 = 0u;
    v17 = wa_sudoku_client_encrypt((__int64)self->_client, (__int64)v7, (__int64)v8, (__int64)&v20);
    sudoku_buf_free(&v22);
    if ( v17 )
    {
      v18 = objc_retainAutoreleasedReturnValue((id)sub_1001121F8(&v20));
      v6 = (NSData *)objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend wrapHTTPPayload:](self, "wrapHTTPPayload:", v18));
      objc_release(v18);
      if ( -[NSData length](v6, "length") )
        goto LABEL_16;
    }
    else
    {
      sudoku_buf_free(&v20);
      v6 = 0;
    }
    -[DLWSudokuBackend setSudokuState:](
      self,
      "setSudokuState:",
      -[DLWSudokuBackend sudokuState](self, "sudokuState") | 0x10);
    goto LABEL_16;
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend encodedTargetAddress](self, "encodedTargetAddress"));
  if ( objc_msgSend(v9, "length") )
  {
    v10 = objc_msgSend(objc_retainAutorelease(v9), "bytes");
    v11 = objc_msgSend(v9, "length");
    v12 = objc_msgSend(objc_retainAutorelease(v4), "bytes");
    v13 = objc_msgSend(v4, "length");
    if ( (unsigned int)wa_sudoku_write_uot_datagram(
                         (__int64)&v22,
                         (__int64)v10,
                         (size_t)v11,
                         (__int64)v12,
                         (size_t)v13,
                         v14,
                         v15,
                         v16,
                         v20,
                         *((_WORD **)&v20 + 1),
                         (void *)v21,
                         *((void **)&v21 + 1),
                         (const void *)v22,
                         *((const void **)&v22 + 1)) )
    {
      v7 = (void *)v23;
      v8 = (void *)v22;
      objc_release(v9);
      goto LABEL_11;
    }
  }
  sudoku_buf_free(&v22);
  -[DLWSudokuBackend setSudokuState:](
    self,
    "setSudokuState:",
    -[DLWSudokuBackend sudokuState](self, "sudokuState") | 0x10);
  objc_release(v9);
LABEL_6:
  v6 = 0;
LABEL_16:
  objc_release(v4);
  return objc_autoreleaseReturnValue(v6);
}