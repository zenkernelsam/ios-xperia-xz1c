// -[DLWIcmpPing sendIcmpPacket] @ 0x1001620ec
void __cdecl -[DLWIcmpPing sendIcmpPacket](DLWIcmpPing *self, SEL a2)
{
  NSData *v3; // x21
  unsigned __int8 *v4; // x20
  int v5; // w0
  int v6; // w2
  char v7; // w8
  unsigned int v8; // w8
  unsigned __int16 *v9; // x9
  unsigned int i; // w10
  int v11; // t1
  ssize_t v12; // x21
  int v13; // w9
  int v14; // w8
  __int64 v15; // x2
  DLWIcmpPing *v16; // x0
  unsigned int v17; // w8
  unsigned __int64 v18; // x8
  unsigned __int64 v19; // x9
  socklen_t v20; // [xsp+Ch] [xbp-84h] BYREF
  sockaddr v21; // [xsp+10h] [xbp-80h] BYREF
  unsigned __int64 v22; // [xsp+20h] [xbp-70h]
  int v23; // [xsp+28h] [xbp-68h]
  _BYTE v24[2]; // [xsp+2Ch] [xbp-64h] BYREF
  __int16 v25; // [xsp+2Eh] [xbp-62h]
  __int16 v26; // [xsp+30h] [xbp-60h]
  __int16 v27; // [xsp+32h] [xbp-5Eh]
  int v28; // [xsp+34h] [xbp-5Ch]
  __int64 v29; // [xsp+38h] [xbp-58h] BYREF
  int v30; // [xsp+40h] [xbp-50h]
  _QWORD v31[4]; // [xsp+48h] [xbp-48h] BYREF

  -[DLWIcmpPing setSequenceNumber:](
    self,
    "setSequenceNumber:",
    (char *)-[DLWIcmpPing sequenceNumber](self, "sequenceNumber") + 1);
  -[DLWIcmpPing setStartedTime:](self, "setStartedTime:", CFAbsoluteTimeGetCurrent());
  v3 = objc_retainAutoreleasedReturnValue(-[DLWIcmpPing address](self, "address"));
  v4 = -[NSData bytes](objc_retainAutorelease(v3), "bytes");
  objc_release(v3);
  v5 = v4[1];
  if ( v5 == 2 )
    v6 = 1;
  else
    v6 = 58;
  -[DLWIcmpPing setSocket:](self, "setSocket:", socket(v5, 2, v6));
  v29 = 0;
  v30 = 500000;
  setsockopt(-[DLWIcmpPing socket](self, "socket"), 0xFFFF, 4101, &v29, 0x10u);
  setsockopt(-[DLWIcmpPing socket](self, "socket"), 0xFFFF, 4102, &v29, 0x10u);
  if ( v4[1] == 2 )
    v7 = 8;
  else
    v7 = 0x80;
  v24[0] = v7;
  v24[1] = 0;
  v25 = 0;
  v26 = __rev16(-[DLWIcmpPing identifier](self, "identifier"));
  v27 = bswap32((unsigned int)-[DLWIcmpPing sequenceNumber](self, "sequenceNumber")) >> 16;
  v28 = 0;
  if ( v4[1] == 2 )
  {
    v8 = 0;
    v9 = (unsigned __int16 *)v24;
    for ( i = 14; i > 3; i -= 2 )
    {
      v11 = *v9++;
      v8 += v11;
    }
    v25 = ~(HIWORD(v8) + v8 + ((unsigned int)(HIWORD(v8) + (unsigned __int16)v8) >> 16));
  }
  if ( sendto(-[DLWIcmpPing socket](self, "socket"), v24, 0xCu, 0, (const sockaddr *)v4, *v4) < 0 )
  {
    v16 = self;
    v15 = 0;
    goto LABEL_18;
  }
  memset(v31, 0, 30);
  *(_QWORD *)&v21.sa_len = 0;
  *(_QWORD *)&v21.sa_data[6] = 0;
  v23 = 0;
  v22 = 0;
  v20 = 28;
  v12 = recvfrom(-[DLWIcmpPing socket](self, "socket"), v31, 0x1Eu, 0, &v21, &v20);
  -[DLWIcmpPing setFinishedTime:](self, "setFinishedTime:", CFAbsoluteTimeGetCurrent());
  if ( v12 < 1 )
    goto LABEL_15;
  v13 = v4[1];
  v14 = v13 - v21.sa_family;
  if ( v13 == v21.sa_family )
  {
    if ( v13 == 30 )
    {
      v18 = bswap64(*((_QWORD *)v4 + 1));
      v19 = bswap64(*(unsigned __int64 *)&v21.sa_data[6]);
      if ( v18 == v19 && (v18 = bswap64(*((_QWORD *)v4 + 2)), v19 = bswap64(v22), v18 == v19) )
      {
        v14 = 0;
      }
      else if ( v18 < v19 )
      {
        v14 = -1;
      }
      else
      {
        v14 = 1;
      }
    }
    else
    {
      if ( v13 != 2 )
        goto LABEL_15;
      v17 = *((_DWORD *)v4 + 1);
      if ( v17 < *(_DWORD *)&v21.sa_data[2] )
        goto LABEL_15;
      v14 = v17 > *(_DWORD *)&v21.sa_data[2];
    }
  }
  if ( !v14 )
  {
    v15 = 1;
    goto LABEL_16;
  }
LABEL_15:
  v15 = 0;
LABEL_16:
  v16 = self;
LABEL_18:
  -[DLWIcmpPing notifyWithSuccess:](v16, "notifyWithSuccess:", v15);
}
