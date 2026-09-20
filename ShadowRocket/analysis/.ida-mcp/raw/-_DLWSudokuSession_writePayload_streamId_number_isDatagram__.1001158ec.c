// -[DLWSudokuSession writePayload:streamId:number:isDatagram:] @ 0x1001158ec size=0x1f8
// local variable allocation has failed, the output may be wrong!
void __cdecl -[DLWSudokuSession writePayload:streamId:number:isDatagram:](
        DLWSudokuSession *self,
        SEL a2,
        id a3,
        unsigned int a4,
        unsigned __int64 a5,
        bool a6)
{
  _BOOL4 v6; // w21
  __int64 v7; // x22
  id v9; // x19
  NSMutableIndexSet *v10; // x23
  __int64 v11; // x21
  unsigned __int8 v12; // w24
  const __CFString *v13; // x2
  void *v14; // x23
  NSMutableIndexSet *v15; // x22
  id v16; // x22
  void *v17; // [xsp+8h] [xbp-78h] BYREF
  __int16 v18; // [xsp+16h] [xbp-6Ah] BYREF
  __int64 v19; // [xsp+18h] [xbp-68h] BYREF
  __int64 v20; // [xsp+20h] [xbp-60h] BYREF
  char v21; // [xsp+2Fh] [xbp-51h] BYREF
  _OWORD v22[2]; // [xsp+30h] [xbp-50h] BYREF

  v6 = a6;
  v7 = *(_QWORD *)&a4;
  v9 = objc_retain(a3);
  if ( -[DLWSudokuSession closed](self, "closed") || v6 || !objc_msgSend(v9, "length") )
  {
    if ( v6 )
    {
      v13 = CFSTR("datagram entered sudoku mux session");
      goto LABEL_15;
    }
  }
  else
  {
    memset(v22, 0, sizeof(v22));
    v10 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession openedStreamIds](self, "openedStreamIds"));
    v11 = (unsigned int)v7;
    v12 = (unsigned __int8)-[NSMutableIndexSet containsIndex:](v10, "containsIndex:", (unsigned int)v7);
    objc_release(v10);
    if ( (v12 & 1) != 0 )
    {
      if ( !(unsigned int)wa_sudoku_mux_write_data(
                            v22,
                            v7,
                            objc_msgSend(objc_retainAutorelease(v9), "bytes"),
                            objc_msgSend(v9, "length")) )
      {
        sudoku_buf_free(v22);
        v13 = CFSTR("encode sudoku mux data failed");
LABEL_15:
        -[DLWSudokuSession closeWithReason:](self, "closeWithReason:", v13);
        goto LABEL_16;
      }
    }
    else
    {
      v21 = 0;
      v19 = 0;
      v20 = 0;
      v18 = 0;
      v17 = 0;
      if ( !(unsigned int)wa_sudoku_read_address(
                            (unsigned __int8 *)objc_msgSend(objc_retainAutorelease(v9), "bytes"),
                            (unsigned __int64)objc_msgSend(v9, "length"),
                            &v21,
                            &v20,
                            &v19,
                            &v18,
                            (unsigned __int64 *)&v17)
        || (v14 = v17, v14 != objc_msgSend(v9, "length"))
        || !(unsigned int)wa_sudoku_mux_write_frame(
                            v22,
                            1,
                            v7,
                            objc_msgSend(objc_retainAutorelease(v9), "bytes"),
                            objc_msgSend(v9, "length")) )
      {
        sudoku_buf_free(v22);
        v13 = CFSTR("encode sudoku mux target failed");
        goto LABEL_15;
      }
      v15 = objc_retainAutoreleasedReturnValue(-[DLWSudokuSession openedStreamIds](self, "openedStreamIds"));
      -[NSMutableIndexSet addIndex:](v15, "addIndex:", v11);
      objc_release(v15);
    }
    v16 = objc_retainAutoreleasedReturnValue((id)sub_1001121F8(v22));
    -[DLWSudokuSession writeMuxPlaintext:tag:](self, "writeMuxPlaintext:tag:", v16, v11);
    objc_release(v16);
  }
LABEL_16:
  objc_release(v9);
}