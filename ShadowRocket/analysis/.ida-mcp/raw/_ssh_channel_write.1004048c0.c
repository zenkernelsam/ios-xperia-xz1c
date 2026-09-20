// _ssh_channel_write @ 0x1004048c0
__int64 __fastcall ssh_channel_write(
        __int64 a1,
        __int64 a2,
        __int64 a3,
        unsigned __int64 a4,
        __int64 a5,
        __int64 a6,
        __int64 a7,
        __int64 a8,
        __int64 a9,
        char *a10,
        __int64 a11,
        __int64 a12,
        __int64 a13,
        int a14,
        __int16 a15,
        char a16,
        char a17,
        char a18,
        char a19,
        char a20,
        char a21,
        char a22,
        char a23,
        char a24,
        char a25)
{
  __int64 v25; // x19
  __int64 v29; // x0
  __int64 v30; // x21
  unsigned __int64 v32; // x8
  int v33; // w8
  int v34; // w0
  _QWORD v35[4]; // [xsp+8h] [xbp-68h] BYREF
  _BYTE v36[9]; // [xsp+2Fh] [xbp-41h] BYREF

  v25 = -1;
  if ( a1 && a3 )
  {
    v29 = sub_100404A0C(a1, a2);
    if ( v29 && (v30 = v29, (*(_BYTE *)(v29 + 32) & 0xA) == 0) )
    {
      v32 = *(unsigned int *)(v29 + 20);
      if ( v32 >= a4 )
        v32 = a4;
      if ( v32 >= *(unsigned int *)(v29 + 28) )
        v25 = *(unsigned int *)(v29 + 28);
      else
        v25 = v32;
      if ( v25 )
      {
        v36[0] = 94;
        v33 = *(_DWORD *)(v29 + 4);
        v36[1] = HIBYTE(v33);
        v36[2] = BYTE2(v33);
        v36[3] = BYTE1(v33);
        v36[4] = v33;
        v36[5] = BYTE3(v25);
        v36[6] = BYTE2(v25);
        v36[7] = BYTE1(v25);
        v36[8] = v25;
        v35[0] = v36;
        v35[1] = 9;
        v35[2] = a3;
        v35[3] = v25;
        v34 = sub_100402188(a1);
        if ( v34 )
          return v34;
        v34 = sub_100404A94(a1, v35, 2, v25 + 9);
        if ( v34 )
          return v34;
        else
          *(_DWORD *)(v30 + 20) -= v25;
      }
      else
      {
        return -2;
      }
    }
    else
    {
      return -8;
    }
  }
  return v25;
}
