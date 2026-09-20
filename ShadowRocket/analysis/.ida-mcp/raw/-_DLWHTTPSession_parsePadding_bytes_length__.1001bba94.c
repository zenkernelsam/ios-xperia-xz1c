// -[DLWHTTPSession parsePadding:bytes:length:] @ 0x1001bba94 size=0x238
void __cdecl -[DLWHTTPSession parsePadding:bytes:length:](
        DLWHTTPSession *self,
        SEL a2,
        $D333D184875D691BB8F8ADEE992CD2EA *a3,
        const char *a4,
        unsigned __int64 a5)
{
  const char *v5; // x21
  const char *v8; // x2
  unsigned __int64 v9; // x3
  NSData *v10; // x21
  DLWMuxSessionDelegate *v11; // x22
  const char *v12; // x25
  unsigned int v13; // w8
  unsigned int v14; // w9
  signed __int64 v15; // x8
  unsigned __int64 var7; // x9
  unsigned int v17; // w8
  int v18; // w8
  unsigned __int64 v19; // x8
  signed __int64 v20; // x22
  NSData *v21; // x23
  DLWMuxSessionDelegate *v22; // x24
  int v23; // w8
  unsigned int var3_high; // w9

  v5 = a4;
  if ( HIBYTE(a3->var3) > 8u )
  {
    v8 = a4;
    v9 = a5;
    goto LABEL_3;
  }
  if ( (__int64)a5 >= 1 )
  {
    v12 = &a4[a5];
    while ( 1 )
    {
      v13 = *(unsigned __int8 *)v5;
      v14 = BYTE5(a3->var3);
      if ( v14 > 1 )
        break;
      if ( !BYTE5(a3->var3) )
      {
        var3_high = HIBYTE(a3->var3);
        HIBYTE(a3->var3) = var3_high + 1;
        if ( var3_high > 7 )
        {
          v9 = v12 - v5;
          v8 = v5;
LABEL_3:
          v10 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v8, v9));
          v11 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
          -[DLWMuxSessionDelegate muxSession:didReadData:withStreamId:](
            v11,
            "muxSession:didReadData:withStreamId:",
            self,
            v10,
            a3->var2);
          objc_release(v11);
          objc_release(v10);
          return;
        }
        BYTE5(a3->var3) = 1;
        v18 = v13 << 8;
LABEL_28:
        *(_DWORD *)&a3->var4 = v18;
LABEL_29:
        ++v5;
        goto LABEL_30;
      }
      if ( v14 == 1 )
      {
        BYTE5(a3->var3) = 2;
        v18 = *(_DWORD *)&a3->var4 | v13;
        goto LABEL_28;
      }
LABEL_30:
      if ( v5 >= v12 )
        return;
    }
    if ( v14 != 2 )
    {
      if ( v14 == 3 )
      {
        v19 = *(unsigned int *)&a3->var4;
        if ( v12 - v5 >= v19 )
          v20 = *(unsigned int *)&a3->var4;
        else
          v20 = v12 - v5;
        if ( v20 )
        {
          v21 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v5, v20));
          v22 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
          -[DLWMuxSessionDelegate muxSession:didReadData:withStreamId:](
            v22,
            "muxSession:didReadData:withStreamId:",
            self,
            v21,
            a3->var2);
          objc_release(v22);
          objc_release(v21);
          LODWORD(v19) = *(_DWORD *)&a3->var4;
        }
        v5 += v20;
        v23 = v19 - v20;
        *(_DWORD *)&a3->var4 = v23;
        if ( !v23 )
          BYTE5(a3->var3) = 4 * (a3->var7 != 0);
      }
      else if ( v14 == 4 )
      {
        v15 = v12 - v5;
        var7 = a3->var7;
        if ( v12 - v5 >= var7 )
          v15 = a3->var7;
        v5 += v15;
        v17 = var7 - v15;
        a3->var7 = v17;
        if ( !v17 )
          BYTE5(a3->var3) = 0;
      }
      goto LABEL_30;
    }
    BYTE5(a3->var3) = 3;
    a3->var7 = v13;
    if ( !*(_DWORD *)&a3->var4 )
      BYTE5(a3->var3) = 4 * (v13 != 0);
    goto LABEL_29;
  }
}