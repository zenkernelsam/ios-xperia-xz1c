// -[DLWSudokuBackend parseUoTBytes:] @ 0x100113ef4 size=0x2c0
bool __cdecl -[DLWSudokuBackend parseUoTBytes:](DLWSudokuBackend *self, SEL a2, id a3)
{
  id v4; // x19
  NSMutableData *v5; // x21
  NSMutableData *v6; // x21
  NSMutableArray *v7; // x21
  void *v8; // x21
  NSMutableData *v9; // x21
  NSMutableData *v10; // x22
  NSMutableData *v11; // x22
  NSUInteger v12; // x23
  unsigned __int64 v13; // x22
  NSMutableData *v14; // x23
  unsigned __int8 *v15; // x24
  NSMutableData *v16; // x25
  NSUInteger v17; // x0
  __int64 v18; // x7
  int v19; // w23
  NSMutableArray *v20; // x23
  NSData *v21; // x24
  NSMutableData *v22; // x23
  NSUInteger v23; // x24
  NSMutableData *v24; // x23
  id v25; // x21
  bool v26; // w20
  __int64 v28; // [xsp+0h] [xbp-70h]
  unsigned __int64 v29; // [xsp+8h] [xbp-68h] BYREF
  __int64 v30; // [xsp+10h] [xbp-60h] BYREF
  __int64 v31; // [xsp+18h] [xbp-58h] BYREF
  __int64 v32; // [xsp+20h] [xbp-50h] BYREF
  unsigned __int16 *v33; // [xsp+28h] [xbp-48h] BYREF

  v4 = objc_retain(a3);
  v5 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend uotIncoming](self, "uotIncoming"));
  objc_release(v5);
  if ( !v5 )
  {
    v6 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithCapacity:](&OBJC_CLASS___NSMutableData, "dataWithCapacity:", 4096));
    -[DLWSudokuBackend setUotIncoming:](self, "setUotIncoming:", v6);
    objc_release(v6);
  }
  v7 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend uotPackets](self, "uotPackets"));
  objc_release(v7);
  if ( !v7 )
  {
    v8 = objc_retainAutoreleasedReturnValue(+[NSMutableArray array](&OBJC_CLASS___NSMutableArray, "array"));
    -[DLWSudokuBackend setUotPackets:](self, "setUotPackets:", v8);
    objc_release(v8);
  }
  v9 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend uotIncoming](self, "uotIncoming"));
  -[NSMutableData appendData:](v9, "appendData:", v4);
  objc_release(v9);
  v10 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend uotIncoming](self, "uotIncoming"));
  -[NSMutableData length](v10, "length");
  objc_release(v10);
  v11 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend uotIncoming](self, "uotIncoming"));
  v12 = -[NSMutableData length](v11, "length");
  objc_release(v11);
  v13 = 0;
  if ( v12 )
  {
    do
    {
      v32 = 0;
      v33 = 0;
      v30 = 0;
      v31 = 0;
      v29 = 0;
      v14 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend uotIncoming](self, "uotIncoming"));
      v15 = (unsigned __int8 *)-[NSMutableData bytes](objc_retainAutorelease(v14), "bytes");
      objc_release(v14);
      v16 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend uotIncoming](self, "uotIncoming"));
      v17 = -[NSMutableData length](v16, "length");
      v19 = wa_sudoku_read_uot_datagram(
              &v15[v13],
              v17 - v13,
              &v33,
              (unsigned __int64 *)&v31,
              &v32,
              &v30,
              &v29,
              v18,
              v28,
              v29,
              SWORD2(v29),
              SHIWORD(v29),
              v30,
              v31,
              v32,
              SWORD2(v32),
              SBYTE6(v32),
              SHIBYTE(v32),
              (unsigned __int64)v33);
      objc_release(v16);
      if ( !v19 )
        break;
      if ( v19 < 0 || !v29 )
      {
        v26 = 0;
        goto LABEL_12;
      }
      v20 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend uotPackets](self, "uotPackets"));
      v21 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v32, v30));
      -[NSMutableArray addObject:](v20, "addObject:", v21);
      objc_release(v21);
      objc_release(v20);
      v13 += v29;
      v22 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend uotIncoming](self, "uotIncoming"));
      v23 = -[NSMutableData length](v22, "length");
      objc_release(v22);
    }
    while ( v13 < v23 );
  }
  v24 = objc_retainAutoreleasedReturnValue(-[DLWSudokuBackend uotIncoming](self, "uotIncoming"));
  v25 = objc_retainAutoreleasedReturnValue((id)sub_100113BF8());
  -[DLWSudokuBackend setUotIncoming:](self, "setUotIncoming:", v25);
  objc_release(v25);
  objc_release(v24);
  v26 = 1;
LABEL_12:
  objc_release(v4);
  return v26;
}