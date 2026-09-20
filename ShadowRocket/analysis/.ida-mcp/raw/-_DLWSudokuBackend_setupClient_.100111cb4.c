// -[DLWSudokuBackend setupClient] @ 0x100111cb4 size=0x334
bool __cdecl -[DLWSudokuBackend setupClient](DLWSudokuBackend *self, SEL a2)
{
  DLWSudokuConfig *v3; // x20
  DLWSudokuConfig *v4; // x21
  DLWServer *v5; // x22
  NSString *v6; // x23
  NSUInteger v7; // x24
  DLWServer *v8; // x20
  wa_crypto_settings_s *v9; // x21
  __int64 v10; // x0
  wa_sudoku_settings_s *v11; // x21
  unsigned __int64 v12; // x0
  int v13; // w24
  bool v14; // w20
  DLWLogger *v16; // x20
  DLWServer *v17; // x19
  NSString *v18; // x21
  DLWSudokuConfig *v19; // x20
  DLWSudokuConfig *v20; // x22
  DLWSudokuConfig *v21; // x23
  __int64 v22; // x2
  __int64 v23; // x3
  __int64 v24; // x4
  __int64 v25; // x5
  __int64 v26; // x6
  __int64 v27; // x7
  wa_sudoku_client_s *v28; // x0
  DLWLogger *v29; // x21
  DLWServer *v30; // x19
  NSString *v31; // x22
  __int128 v32; // [xsp+0h] [xbp-50h]
  __int128 v33[3]; // [xsp+10h] [xbp-40h] BYREF

  if ( ((unsigned int)-[DLWSudokuBackend sudokuState](self, "sudokuState") & 1) != 0 )
    return 1;
  v3 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
  if ( !-[DLWSudokuConfig validMethod](v3, "validMethod") )
    goto LABEL_10;
  v4 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
  if ( !-[DLWSudokuConfig validHTTPMask](v4, "validHTTPMask") )
  {
    objc_release(v4);
LABEL_10:
    objc_release(v3);
    goto LABEL_11;
  }
  v5 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v6 = objc_retainAutoreleasedReturnValue(-[DLWServer password](v5, "password"));
  v7 = -[NSString length](v6, "length");
  objc_release(v6);
  objc_release(v5);
  objc_release(v4);
  objc_release(v3);
  if ( !v7 )
  {
LABEL_11:
    -[DLWSudokuBackend setSudokuState:](
      self,
      "setSudokuState:",
      -[DLWSudokuBackend sudokuState](self, "sudokuState") | 0x10);
    return 0;
  }
  v8 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
  v9 = -[DLWServer settings](v8, "settings");
  objc_release(v8);
  v10 = sub_1000EB1B8(v9);
  if ( !v10 )
  {
    -[DLWSudokuBackend setSudokuState:](
      self,
      "setSudokuState:",
      -[DLWSudokuBackend sudokuState](self, "sudokuState") | 0x10);
    if ( byte_100804E10 == 1 )
    {
      v16 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v17 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v18 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v17, "uuid"));
      -[DLWLogger log:format:](v16, "log:format:", 0, CFSTR("backend sudoku <%@> create settings failed"), v18);
      objc_release(v18);
      objc_release(v17);
      objc_release(v16);
    }
    return 0;
  }
  v11 = (wa_sudoku_settings_s *)v10;
  v12 = -[DLWSudokuBackend effectiveMode](self, "effectiveMode");
  if ( v12 > 2 )
    v13 = 16;
  else
    v13 = dword_10055F800[v12];
  v19 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
  LODWORD(v33[0]) = -[DLWSudokuConfig paddingMin](v19, "paddingMin");
  v20 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
  DWORD1(v33[0]) = -[DLWSudokuConfig paddingMax](v20, "paddingMax");
  v21 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
  DWORD2(v33[0]) = -[DLWSudokuConfig packedDownlink](v21, "packedDownlink");
  HIDWORD(v33[0]) = v13;
  objc_release(v21);
  objc_release(v20);
  objc_release(v19);
  v28 = (wa_sudoku_client_s *)wa_sudoku_client_new(
                                (const char **)&v11->var0,
                                (unsigned int *)v33,
                                v22,
                                v23,
                                v24,
                                v25,
                                v26,
                                v27,
                                v32,
                                v33[0],
                                v33[1],
                                v33[2]);
  self->_client = v28;
  v14 = v28 != 0;
  if ( v28 )
  {
    self->_settings = v11;
    -[DLWSudokuBackend setSudokuState:](
      self,
      "setSudokuState:",
      -[DLWSudokuBackend sudokuState](self, "sudokuState") | 1);
  }
  else
  {
    -[DLWSudokuBackend setSudokuState:](
      self,
      "setSudokuState:",
      -[DLWSudokuBackend sudokuState](self, "sudokuState") | 0x10);
    if ( byte_100804E10 == 1 )
    {
      v29 = objc_retainAutoreleasedReturnValue(+[DLWLogger sharedInstance](&OBJC_CLASS___DLWLogger, "sharedInstance"));
      v30 = objc_retainAutoreleasedReturnValue(-[DLWBackend server](self, "server"));
      v31 = objc_retainAutoreleasedReturnValue(-[DLWServer uuid](v30, "uuid"));
      -[DLWLogger log:format:](v29, "log:format:", 0, CFSTR("backend sudoku <%@> create client failed"), v31);
      objc_release(v31);
      objc_release(v30);
      objc_release(v29);
    }
  }
  return v14;
}