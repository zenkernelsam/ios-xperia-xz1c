// -[DLWSudokuBackend decodeWebSocketFramesAppendingTo:state:] @ 0x100113878 size=0x380
id __cdecl -[DLWSudokuBackend decodeWebSocketFramesAppendingTo:state:](
        DLWSudokuBackend *self,
        SEL a2,
        id a3,
        signed __int64 *a4)
{
  NSMutableData *v6; // x19
  NSMutableData *v7; // x23
  void *v8; // x22
  NSMutableData *v9; // x23
  NSUInteger v10; // x24
  unsigned __int64 v11; // x23
  DLWSudokuConfig *v12; // x24
  unsigned int v13; // w25
  NSMutableData *v14; // x24
  char *v15; // x26
  NSMutableData *v16; // x25
  int v17; // w24
  unsigned __int128 v18; // kr00_16
  __int128 v19; // q0
  __int64 v20; // x28
  NSMutableData *v21; // x24
  int v22; // w25
  int v23; // w8
  DLWBackendDelegate *v24; // x24
  id v25; // x25
  NSMutableData *v26; // x24
  NSUInteger v27; // x25
  NSMutableData *v28; // x20
  NSMutableData *v29; // x21
  id v30; // x22
  NSMutableData *v31; // x0
  _OWORD v33[2]; // [xsp+0h] [xbp-D0h] BYREF
  int v34; // [xsp+28h] [xbp-A8h] BYREF
  unsigned __int8 v35; // [xsp+2Fh] [xbp-A1h] BYREF
  __int128 v36; // [xsp+30h] [xbp-A0h] BYREF
  __int128 v37; // [xsp+40h] [xbp-90h]
  __int128 v38; // [xsp+50h] [xbp-80h] BYREF
  unsigned __int128 v39; // [xsp+60h] [xbp-70h]
  __int128 v40; // [xsp+70h] [xbp-60h]

  v6 = (NSMutableData *)objc_retain(a3);
  v7 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend httpPayloadIncoming](self, "httpPayloadIncoming"));
  v8 = -[NSMutableData length](v7, "length");
  objc_release(v7);
  v9 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend httpPayloadIncoming](self, "httpPayloadIncoming"));
  v10 = -[NSMutableData length](v9, "length");
  objc_release(v9);
  v11 = 0;
  if ( v10 )
  {
    do
    {
      v12 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend config](self, "config"));
      v13 = -[DLWSudokuConfig httpMaskMode](v12, "httpMaskMode");
      objc_release(v12);
      if ( v13 != 1 )
        break;
      v39 = 0u;
      v40 = 0u;
      v38 = 0u;
      v14 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend httpPayloadIncoming](self, "httpPayloadIncoming"));
      v15 = (char *)-[NSMutableData bytes](objc_retainAutorelease(v14), "bytes");
      objc_release(v14);
      v16 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend httpPayloadIncoming](self, "httpPayloadIncoming"));
      v17 = wa_sudoku_httpmask_websocket_read_frame_view(
              &v15[v11],
              (char *)-[NSMutableData length](v16, "length") - v11,
              &v38);
      objc_release(v16);
      if ( v17 < 1 )
      {
        if ( !v17 )
          break;
LABEL_25:
        v28 = 0;
        *a4 = 18;
        goto LABEL_30;
      }
      v18 = v39;
      v19 = 0u;
      v36 = 0u;
      v37 = 0u;
      v20 = v40;
      if ( DWORD2(v38) )
      {
        v35 = 0;
        v34 = 0;
        *(_QWORD *)&v33[0] = 0;
        v21 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend httpPayloadIncoming](self, "httpPayloadIncoming"));
        v22 = wa_sudoku_httpmask_websocket_read_frame(
                &v15[v11],
                (char *)-[NSMutableData length](v21, "length") - v11,
                &v35,
                &v34,
                &v36,
                v33);
        objc_release(v21);
        if ( v22 < 1 || *(_QWORD *)&v33[0] != v20 || (v23 = v35, v35 != (unsigned __int8)v38) || v34 != DWORD1(v38) )
        {
LABEL_23:
          sudoku_buf_free(&v36);
          *a4 = 18;
          v28 = 0;
          goto LABEL_30;
        }
        v19 = 0u;
        v18 = __PAIR128__(v36, v37);
      }
      else
      {
        v23 = (unsigned __int8)v38;
      }
      if ( v23 == 9 )
      {
        v33[0] = v19;
        v33[1] = v19;
        if ( (unsigned int)wa_sudoku_httpmask_websocket_write_frame(v33, 10, 1, v18, *((_QWORD *)&v18 + 1)) )
        {
          v24 = objc_retainAutoreleasedReturnValue(-[DLWBackend delegate](self, "delegate"));
          v25 = objc_retainAutoreleasedReturnValue((id)sub_1001121F8(v33));
          -[DLWBackendDelegate writeProxyWithData:startWriting:](v24, "writeProxyWithData:startWriting:", v25, 0);
          objc_release(v25);
          objc_release(v24);
        }
      }
      else
      {
        if ( v23 == 8 )
          goto LABEL_23;
        if ( (v23 & 0xFFFFFFFD) == 0 && *((_QWORD *)&v18 + 1) )
        {
          if ( !v6 )
            v6 = objc_retainAutoreleasedReturnValue(
                   +[NSMutableData dataWithCapacity:](
                     &OBJC_CLASS___NSMutableData,
                     "dataWithCapacity:",
                     v8,
                     *(double *)&v19));
          -[NSMutableData appendBytes:length:](v6, "appendBytes:length:", v18, *(double *)&v19);
        }
      }
      sudoku_buf_free(&v36);
      if ( !v20 )
        goto LABEL_25;
      v11 += v20;
      v26 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend httpPayloadIncoming](self, "httpPayloadIncoming"));
      v27 = -[NSMutableData length](v26, "length");
      objc_release(v26);
    }
    while ( v11 < v27 );
  }
  v29 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend httpPayloadIncoming](self, "httpPayloadIncoming"));
  v30 = objc_retainAutoreleasedReturnValue((id)sub_100113BF8());
  -[DLWSudokuBackend setHttpPayloadIncoming:](self, "setHttpPayloadIncoming:", v30);
  objc_release(v30);
  objc_release(v29);
  if ( -[NSMutableData length](v6, "length") )
    v31 = v6;
  else
    v31 = 0;
  v28 = objc_retain(v31);
LABEL_30:
  objc_release(v6);
  return objc_autoreleaseReturnValue(v28);
}