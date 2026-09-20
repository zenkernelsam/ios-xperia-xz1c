// -[DLWHTTPSession parseGrpc:bytes:length:] @ 0x1001bbccc size=0x2c4
void __cdecl -[DLWHTTPSession parseGrpc:bytes:length:](
        DLWHTTPSession *self,
        SEL a2,
        $F26CF54D755CE133A893E69173E151AA *a3,
        const char *a4,
        unsigned __int64 a5)
{
  const char *v5; // x21
  const char *v8; // x26
  const __CFString *v9; // x20
  __int64 v10; // x8
  unsigned int v11; // w9
  unsigned __int64 var8; // x8
  unsigned __int64 v13; // x9
  unsigned __int64 v14; // x23
  NSData *v15; // x24
  DLWMuxSessionDelegate *v16; // x25
  int v17; // w9
  int v18; // w8
  char v19; // w8
  unsigned int v20; // w9
  int v21; // w10
  unsigned int v22; // w9
  char var3_high; // w9

  if ( (__int64)a5 < 1 )
    return;
  v5 = a4;
  v8 = &a4[a5];
  v9 = CFSTR("grpc invalid compression identifier");
  while ( 1 )
  {
    v10 = *(unsigned __int8 *)v5;
    v11 = BYTE5(a3->var3);
    if ( v11 <= 3 )
    {
      if ( BYTE5(a3->var3) <= 1u )
      {
        if ( BYTE5(a3->var3) )
        {
          *(_DWORD *)&a3->var4 = (_DWORD)v10 << 24;
          BYTE5(a3->var3) = 2;
        }
        else
        {
          if ( *v5 )
            goto LABEL_48;
          BYTE5(a3->var3) = 1;
        }
        goto LABEL_38;
      }
      if ( v11 == 2 )
      {
        *(_DWORD *)&a3->var4 |= (_DWORD)v10 << 16;
        BYTE5(a3->var3) = 3;
        goto LABEL_38;
      }
      if ( v11 == 3 )
      {
        *(_DWORD *)&a3->var4 |= (_DWORD)v10 << 8;
        BYTE5(a3->var3) = 4;
LABEL_38:
        ++v5;
        goto LABEL_39;
      }
      goto LABEL_39;
    }
    if ( BYTE5(a3->var3) > 5u )
      break;
    if ( v11 == 4 )
    {
      v18 = *(_DWORD *)&a3->var4 | v10;
      *(_DWORD *)&a3->var4 = v18;
      if ( v18 )
        v19 = 5;
      else
        v19 = 0;
LABEL_37:
      BYTE5(a3->var3) = v19;
      goto LABEL_38;
    }
    if ( v11 == 5 )
    {
      if ( (_DWORD)v10 != 10 )
      {
        v9 = CFSTR("grpc invalid field string type");
        goto LABEL_48;
      }
      *(_WORD *)((char *)&a3->var3 + 5) = 6;
      HIBYTE(a3->var3) = 0;
      *(_QWORD *)&a3->var4 = (unsigned int)(*(_DWORD *)&a3->var4 - 1);
      goto LABEL_38;
    }
LABEL_39:
    if ( v5 >= v8 )
      return;
  }
  if ( v11 == 6 )
  {
    v20 = BYTE6(a3->var3);
    if ( v20 > 9 || (v21 = *(_DWORD *)&a3->var4) == 0 )
    {
LABEL_45:
      v9 = CFSTR("grpc binary.ReadUvarint: varint overflows a 64-bit integer");
      goto LABEL_48;
    }
    *(_DWORD *)&a3->var4 = v21 - 1;
    v22 = v20 + 1;
    BYTE6(a3->var3) = v22;
    if ( (v10 & 0x80) != 0 )
    {
      var3_high = HIBYTE(a3->var3);
      a3->var8 |= (unsigned __int64)(v10 & 0x7F) << var3_high;
      HIBYTE(a3->var3) = var3_high + 7;
      goto LABEL_38;
    }
    if ( v22 == 10 && (unsigned int)v10 > 1 )
      goto LABEL_45;
    a3->var8 |= v10 << HIBYTE(a3->var3);
    v19 = 7;
    goto LABEL_37;
  }
  if ( v11 != 7 )
    goto LABEL_39;
  v13 = *(unsigned int *)&a3->var4;
  var8 = a3->var8;
  if ( v8 - v5 >= var8 )
    v14 = a3->var8;
  else
    v14 = v8 - v5;
  if ( v14 <= v13 )
  {
    if ( v14 )
    {
      v15 = objc_retainAutoreleasedReturnValue(+[NSData dataWithBytes:length:](&OBJC_CLASS___NSData, "dataWithBytes:length:", v5, v14));
      v16 = objc_retainAutoreleasedReturnValue(-[DLWMuxSession delegate](self, "delegate"));
      -[DLWMuxSessionDelegate muxSession:didReadData:withStreamId:](
        v16,
        "muxSession:didReadData:withStreamId:",
        self,
        v15,
        a3->var2);
      objc_release(v16);
      objc_release(v15);
      LODWORD(v13) = *(_DWORD *)&a3->var4;
      LODWORD(var8) = a3->var8;
    }
    v5 += v14;
    v17 = v13 - v14;
    *(_DWORD *)&a3->var4 = v17;
    a3->var8 = var8 - v14;
    if ( v17 )
    {
      if ( (_DWORD)var8 == (_DWORD)v14 )
        BYTE5(a3->var3) = 5;
    }
    else
    {
      BYTE5(a3->var3) = 0;
    }
    goto LABEL_39;
  }
  v9 = CFSTR("grpc chunk length less than payload length");
LABEL_48:
  -[DLWHTTPSession closeWithReason:](self, "closeWithReason:", v9);
}