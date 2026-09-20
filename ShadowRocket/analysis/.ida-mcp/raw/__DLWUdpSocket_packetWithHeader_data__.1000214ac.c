// +[DLWUdpSocket packetWithHeader:data:] @ 0x1000214ac size=0x26c
id __cdecl +[DLWUdpSocket packetWithHeader:data:](id a1, SEL a2, id a3, id a4)
{
  id v5; // x19
  id v6; // x20
  char *v7; // x23
  void *v8; // x21
  NSMutableData *v9; // x21
  unsigned int v11; // w24
  _QWORD *v12; // x22
  __int128 v13; // q0
  unsigned int v14; // w8
  unsigned __int64 v15; // t2
  unsigned __int64 v16; // t2
  __int64 v17; // x8
  int v18; // w9
  __int64 v19; // x10
  unsigned __int64 v20; // t2

  v5 = objc_retain(a3);
  v6 = objc_retain(a4);
  if ( objc_msgSend(v5, "length")
    && (v7 = (char *)objc_msgSend(v5, "udpHeaderLength"), v7 <= objc_msgSend(v5, "length"))
    && (v8 = objc_msgSend(v6, "length"), &v7[(_QWORD)objc_msgSend(v6, "length")] <= (char *)0xFFFE) )
  {
    v11 = (_DWORD)v8 + (_DWORD)v7;
    v9 = objc_retainAutoreleasedReturnValue(+[NSMutableData dataWithLength:](&OBJC_CLASS___NSMutableData, "dataWithLength:", &v7[(_QWORD)v8]));
    v12 = -[NSMutableData mutableBytes](objc_retainAutorelease(v9), "mutableBytes");
    memcpy(v12, objc_msgSend(objc_retainAutorelease(v5), "bytes"), (size_t)v7);
    if ( objc_msgSend(v6, "length") )
      memcpy(&v7[(_QWORD)v12], objc_msgSend(objc_retainAutorelease(v6), "bytes"), (size_t)objc_msgSend(v6, "length"));
    if ( v7 == (char *)48 )
    {
      v13 = *(_OWORD *)(v12 + 3);
      *(_OWORD *)(v12 + 3) = *(_OWORD *)(v12 + 1);
      *(_OWORD *)(v12 + 1) = v13;
      v14 = bswap32(v11 - 40) >> 16;
      *((_WORD *)v12 + 2) = v14;
      *(_DWORD *)v12 &= 0xFFFF0FF0;
      HIDWORD(v15) = *((_DWORD *)v12 + 10);
      LODWORD(v15) = HIDWORD(v15);
      *((_DWORD *)v12 + 10) = v15 >> 16;
      *((_DWORD *)v12 + 11) = (unsigned __int16)v14;
      *((_WORD *)v12 + 23) = sub_100021188(v12);
    }
    else
    {
      *(int32x2_t *)((char *)v12 + 12) = vrev64_s32(*(int32x2_t *)((char *)v12 + 12));
      *((_WORD *)v12 + 1) = bswap32(v11) >> 16;
      *((_BYTE *)v12 + 1) = 0;
      HIDWORD(v16) = *((_DWORD *)v12 + 5);
      LODWORD(v16) = HIDWORD(v16);
      *((_DWORD *)v12 + 5) = v16 >> 16;
      *((_WORD *)v12 + 12) = bswap32((unsigned int)objc_msgSend(v6, "length") + 8) >> 16;
      *((_WORD *)v12 + 5) = 0;
      *((_WORD *)v12 + 13) = 0;
      v17 = v12[1] + __CFADD__(v12[1], *v12) + *v12;
      v18 = (*(_BYTE *)v12 & 0xF) - 3;
      v19 = 16;
      do
      {
        v17 += *(unsigned int *)((char *)v12 + v19);
        --v18;
        v19 += 4;
      }
      while ( v18 > 1 );
      HIDWORD(v20) = (unsigned __int64)(__ROR8__(v17, 32) + v17) >> 32;
      LODWORD(v20) = HIDWORD(v20);
      *((_WORD *)v12 + 5) = ~(((unsigned int)(v20 >> 16) + HIDWORD(v20)) >> 16);
      *((_WORD *)v12 + 13) = sub_100021108(v12);
    }
  }
  else
  {
    v9 = 0;
  }
  objc_release(v6);
  objc_release(v5);
  return objc_autoreleaseReturnValue(v9);
}