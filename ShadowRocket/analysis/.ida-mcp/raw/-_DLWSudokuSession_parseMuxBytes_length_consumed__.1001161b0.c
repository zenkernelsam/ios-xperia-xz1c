// -[DLWSudokuSession parseMuxBytes:length:consumed:] @ 0x1001161b0 size=0x360
bool __cdecl -[DLWSudokuSession parseMuxBytes:length:consumed:](
        DLWSudokuSession *self,
        SEL a2,
        const char *a3,
        unsigned __int64 a4,
        unsigned __int64 *a5)
{
  unsigned __int64 v9; // x26
  int v10; // w0
  __int64 v11; // x28
  NSMutableIndexSet *v12; // x23
  unsigned int v13; // w24
  __int64 v14; // x25
  NSData *v15; // x23
  DLWMuxSessionDelegate *v16; // x24
  NSMutableIndexSet *v17; // x23
  NSMutableIndexSet *v18; // x23
  NSMutableIndexSet *v19; // x24
  unsigned int v20; // w25
  NSMutableIndexSet *v21; // x23
  NSMutableIndexSet *v22; // x23
  NSMutableIndexSet *v23; // x24
  unsigned int v24; // w25
  NSMutableIndexSet *v25; // x23
  NSMutableIndexSet *v26; // x23
  unsigned int v27; // w24
  NSMutableIndexSet *v28; // x23
  __int64 v30; // [xsp+0h] [xbp-70h] BYREF
  __int64 v31; // [xsp+8h] [xbp-68h] BYREF
  __int64 v32; // [xsp+10h] [xbp-60h] BYREF
  unsigned int v33; // [xsp+18h] [xbp-58h] BYREF
  unsigned __int8 v34; // [xsp+1Fh] [xbp-51h] BYREF

  if ( a4 )
  {
    v9 = 0;
    while ( 1 )
    {
      v34 = 0;
      v33 = 0;
      v31 = 0;
      v32 = 0;
      v30 = 0;
      v10 = wa_sudoku_mux_read_frame(&a3[v9], a4 - v9, &v34, &v33, &v32, &v31, &v30);
      if ( !v10 )
        goto LABEL_30;
      if ( v10 < 0 || (v11 = v30) == 0 )
      {
        -[DLWSudokuSession closeWithReason:](self, "closeWithReason:", CFSTR("invalid sudoku mux frame"));
        return 0;
      }
      if ( v34 > 2u )
        break;
      if ( v34 == 1 )
      {
        -[DLWSudokuSession resetUnexpectedStream:](self, "resetUnexpectedStream:", v33);
        goto LABEL_26;
      }
      if ( v34 == 2 )
      {
        v12 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession streamIds](self, "streamIds"));
        v13 = (unsigned int)-[NSMutableIndexSet containsIndex:](v12, "containsIndex:", v33);
        v14 = v31;
        objc_release(v12);
        if ( v13 )
        {
          if ( v14 )
          {
            v15 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v32, v31));
            v16 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
            -[DLWMuxSessionDelegate muxSession:didReadData:withStreamId:](
              v16,
              "muxSession:didReadData:withStreamId:",
              self,
              v15,
              v33);
            objc_release(v16);
LABEL_25:
            objc_release(v15);
          }
        }
      }
LABEL_26:
      if ( -[DLWSudokuSession closed](self, "closed") )
        return 0;
      v9 += v11;
      if ( v9 >= a4 )
        goto LABEL_30;
    }
    if ( v34 == 3 )
    {
      v18 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession openedStreamIds](self, "openedStreamIds"));
      if ( (unsigned int)-[NSMutableIndexSet containsIndex:](v18, "containsIndex:", v33) )
      {
        objc_release(v18);
      }
      else
      {
        v23 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession closingStreamIds](self, "closingStreamIds"));
        v24 = (unsigned int)-[NSMutableIndexSet containsIndex:](v23, "containsIndex:", v33);
        objc_release(v23);
        objc_release(v18);
        if ( !v24 )
          goto LABEL_26;
      }
      v25 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession openedStreamIds](self, "openedStreamIds"));
      -[NSMutableIndexSet removeIndex:](v25, "removeIndex:", v33);
      objc_release(v25);
      v26 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession closingStreamIds](self, "closingStreamIds"));
      v27 = (unsigned int)-[NSMutableIndexSet containsIndex:](v26, "containsIndex:", v33);
      objc_release(v26);
      if ( v27 )
      {
        v28 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession closingStreamIds](self, "closingStreamIds"));
        -[NSMutableIndexSet removeIndex:](v28, "removeIndex:", v33);
        objc_release(v28);
        v15 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
        -[NSData muxSession:didFinishClosingStreamId:](v15, "muxSession:didFinishClosingStreamId:", self, v33);
        goto LABEL_25;
      }
    }
    else
    {
      if ( v34 != 4 )
        goto LABEL_26;
      v17 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession openedStreamIds](self, "openedStreamIds"));
      if ( (unsigned int)-[NSMutableIndexSet containsIndex:](v17, "containsIndex:", v33) )
      {
        objc_release(v17);
      }
      else
      {
        v19 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession closingStreamIds](self, "closingStreamIds"));
        v20 = (unsigned int)-[NSMutableIndexSet containsIndex:](v19, "containsIndex:", v33);
        objc_release(v19);
        objc_release(v17);
        if ( !v20 )
          goto LABEL_26;
      }
      v21 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession openedStreamIds](self, "openedStreamIds"));
      -[NSMutableIndexSet removeIndex:](v21, "removeIndex:", v33);
      objc_release(v21);
      v22 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession closingStreamIds](self, "closingStreamIds"));
      -[NSMutableIndexSet removeIndex:](v22, "removeIndex:", v33);
      objc_release(v22);
    }
    v15 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
    -[NSData muxSession:didDisconnectWithStreamId:](v15, "muxSession:didDisconnectWithStreamId:", self, v33);
    goto LABEL_25;
  }
  v9 = 0;
LABEL_30:
  *a5 = v9;
  return 1;
}