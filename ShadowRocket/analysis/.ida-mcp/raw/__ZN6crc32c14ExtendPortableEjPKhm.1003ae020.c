// __ZN6crc32c14ExtendPortableEjPKhm @ 0x1003ae020
__int64 __fastcall crc32c::ExtendPortable(crc32c *this, unsigned __int64 a2, const unsigned __int8 *a3)
{
  const unsigned __int8 *v3; // x8
  unsigned int v4; // w10
  unsigned __int64 v5; // x11
  unsigned __int8 *v8; // x13
  int v9; // t1
  unsigned int v10; // w14
  unsigned int v11; // w3
  unsigned int v12; // w11
  unsigned int v13; // w12
  const unsigned __int8 *v14; // x15
  __int64 v15; // x10
  int v20; // t1
  unsigned int v21; // w3
  unsigned int v22; // w5
  unsigned int v23; // w12
  unsigned int v24; // w11
  unsigned int v25; // w14
  unsigned int v26; // w3
  unsigned int v27; // w12
  unsigned int v28; // w5
  unsigned int v29; // w14
  unsigned int v30; // w11
  unsigned int v31; // w12
  unsigned int v32; // w5
  __int64 v33; // x13
  unsigned int v34; // w10
  int v35; // t1
  __int64 v36; // x13
  unsigned int v37; // w10
  __int64 v38; // x13
  unsigned int v39; // w10
  __int64 v40; // x12
  __int64 v41; // x11
  int v42; // t1

  v3 = &a3[a2];
  v4 = ~(_DWORD)this;
  v5 = (a2 + 3) & 0xFFFFFFFFFFFFFFFCLL;
  if ( (unsigned __int64)&a3[a2] < v5 || v5 == a2 )
  {
    v5 = a2;
    _X13 = (const unsigned __int8 *)a2;
  }
  else
  {
    v8 = (unsigned __int8 *)a2;
    do
    {
      v9 = *v8++;
      v4 = dword_10060B5A0[(unsigned __int8)v4 ^ v9] ^ (v4 >> 8);
    }
    while ( v8 != (unsigned __int8 *)v5 );
    _X13 = (const unsigned __int8 *)((a2 + 3) & 0xFFFFFFFFFFFFFFFCLL);
  }
  if ( (__int64)&v3[-v5] >= 16 )
  {
    v10 = *((_DWORD *)_X13 + 1);
    v11 = *(_DWORD *)_X13 ^ v4;
    v13 = *((_DWORD *)_X13 + 2);
    v12 = *((_DWORD *)_X13 + 3);
    v14 = _X13 + 16;
    v15 = v3 - (_X13 + 16);
    if ( v15 >= 257 )
    {
      do
      {
        __asm { PRFM            #1, [X13,#0x110] }
        v20 = *((_DWORD *)_X13 + 16);
        _X13 += 64;
        v21 = dword_10060B9A0[(unsigned __int8)v11]
            ^ *((_DWORD *)_X13 - 12)
            ^ dword_10060BDA0[BYTE1(v11)]
            ^ dword_10060C1A0[BYTE2(v11)]
            ^ dword_10060C5A0[HIBYTE(v11)];
        v22 = dword_10060B9A0[(unsigned __int8)v10]
            ^ *((_DWORD *)_X13 - 11)
            ^ dword_10060BDA0[BYTE1(v10)]
            ^ dword_10060C1A0[BYTE2(v10)]
            ^ dword_10060C5A0[HIBYTE(v10)];
        v23 = dword_10060B9A0[(unsigned __int8)v13]
            ^ *((_DWORD *)_X13 - 10)
            ^ dword_10060BDA0[BYTE1(v13)]
            ^ dword_10060C1A0[BYTE2(v13)]
            ^ dword_10060C5A0[HIBYTE(v13)];
        v24 = dword_10060B9A0[(unsigned __int8)v12]
            ^ *((_DWORD *)_X13 - 9)
            ^ dword_10060BDA0[BYTE1(v12)]
            ^ dword_10060C1A0[BYTE2(v12)]
            ^ dword_10060C5A0[HIBYTE(v12)];
        v25 = dword_10060B9A0[(unsigned __int8)v21]
            ^ *((_DWORD *)_X13 - 8)
            ^ dword_10060BDA0[BYTE1(v21)]
            ^ dword_10060C1A0[BYTE2(v21)]
            ^ dword_10060C5A0[HIBYTE(v21)];
        v26 = dword_10060B9A0[(unsigned __int8)v22]
            ^ *((_DWORD *)_X13 - 7)
            ^ dword_10060BDA0[BYTE1(v22)]
            ^ dword_10060C1A0[BYTE2(v22)]
            ^ dword_10060C5A0[HIBYTE(v22)];
        v27 = dword_10060B9A0[(unsigned __int8)v23]
            ^ *((_DWORD *)_X13 - 6)
            ^ dword_10060BDA0[BYTE1(v23)]
            ^ dword_10060C1A0[BYTE2(v23)]
            ^ dword_10060C5A0[HIBYTE(v23)];
        v28 = dword_10060B9A0[(unsigned __int8)v24]
            ^ *((_DWORD *)_X13 - 5)
            ^ dword_10060BDA0[BYTE1(v24)]
            ^ dword_10060C1A0[BYTE2(v24)]
            ^ dword_10060C5A0[HIBYTE(v24)];
        v29 = dword_10060B9A0[(unsigned __int8)v25]
            ^ *((_DWORD *)_X13 - 4)
            ^ dword_10060BDA0[BYTE1(v25)]
            ^ dword_10060C1A0[BYTE2(v25)]
            ^ dword_10060C5A0[HIBYTE(v25)];
        v30 = dword_10060B9A0[(unsigned __int8)v26]
            ^ *((_DWORD *)_X13 - 3)
            ^ dword_10060BDA0[BYTE1(v26)]
            ^ dword_10060C1A0[BYTE2(v26)]
            ^ dword_10060C5A0[HIBYTE(v26)];
        v31 = dword_10060B9A0[(unsigned __int8)v27]
            ^ *((_DWORD *)_X13 - 2)
            ^ dword_10060BDA0[BYTE1(v27)]
            ^ dword_10060C1A0[BYTE2(v27)]
            ^ dword_10060C5A0[HIBYTE(v27)];
        v32 = dword_10060B9A0[(unsigned __int8)v28]
            ^ *((_DWORD *)_X13 - 1)
            ^ dword_10060BDA0[BYTE1(v28)]
            ^ dword_10060C1A0[BYTE2(v28)]
            ^ dword_10060C5A0[HIBYTE(v28)];
        v11 = dword_10060B9A0[(unsigned __int8)v29]
            ^ v20
            ^ dword_10060BDA0[BYTE1(v29)]
            ^ dword_10060C1A0[BYTE2(v29)]
            ^ dword_10060C5A0[HIBYTE(v29)];
        v10 = dword_10060B9A0[(unsigned __int8)v30]
            ^ *((_DWORD *)_X13 + 1)
            ^ dword_10060BDA0[BYTE1(v30)]
            ^ dword_10060C1A0[BYTE2(v30)]
            ^ dword_10060C5A0[HIBYTE(v30)];
        v13 = dword_10060B9A0[(unsigned __int8)v31]
            ^ *((_DWORD *)_X13 + 2)
            ^ dword_10060BDA0[BYTE1(v31)]
            ^ dword_10060C1A0[BYTE2(v31)]
            ^ dword_10060C5A0[HIBYTE(v31)];
        v12 = dword_10060B9A0[(unsigned __int8)v32]
            ^ *((_DWORD *)_X13 + 3)
            ^ dword_10060BDA0[BYTE1(v32)]
            ^ dword_10060C1A0[BYTE2(v32)]
            ^ dword_10060C5A0[HIBYTE(v32)];
        v15 -= 64;
      }
      while ( v15 > 256 );
      v14 = _X13 + 16;
    }
    if ( v15 >= 16 )
    {
      v15 = &a3[a2] - v14;
      do
      {
        v11 = dword_10060B9A0[(unsigned __int8)v11]
            ^ *(_DWORD *)v14
            ^ dword_10060BDA0[BYTE1(v11)]
            ^ dword_10060C1A0[BYTE2(v11)]
            ^ dword_10060C5A0[HIBYTE(v11)];
        v10 = dword_10060B9A0[(unsigned __int8)v10]
            ^ *((_DWORD *)v14 + 1)
            ^ dword_10060BDA0[BYTE1(v10)]
            ^ dword_10060C1A0[BYTE2(v10)]
            ^ dword_10060C5A0[HIBYTE(v10)];
        v13 = dword_10060B9A0[(unsigned __int8)v13]
            ^ *((_DWORD *)v14 + 2)
            ^ dword_10060BDA0[BYTE1(v13)]
            ^ dword_10060C1A0[BYTE2(v13)]
            ^ dword_10060C5A0[HIBYTE(v13)];
        v12 = dword_10060B9A0[(unsigned __int8)v12]
            ^ *((_DWORD *)v14 + 3)
            ^ dword_10060BDA0[BYTE1(v12)]
            ^ dword_10060C1A0[BYTE2(v12)]
            ^ dword_10060C5A0[HIBYTE(v12)];
        v14 += 16;
        v15 -= 16;
      }
      while ( v15 > 15 );
    }
    if ( v15 < 4 )
    {
      v34 = v11;
    }
    else
    {
      v33 = &a3[a2] - v14;
      do
      {
        v34 = v10;
        v10 = v13;
        v13 = v12;
        v35 = *(_DWORD *)v14;
        v14 += 4;
        v12 = dword_10060B9A0[(unsigned __int8)v11]
            ^ v35
            ^ dword_10060BDA0[BYTE1(v11)]
            ^ dword_10060C1A0[BYTE2(v11)]
            ^ dword_10060C5A0[HIBYTE(v11)];
        v33 -= 4;
        v11 = v34;
      }
      while ( v33 > 3 );
    }
    v36 = 4;
    do
    {
      v34 = dword_10060B5A0[(unsigned __int8)v34] ^ (v34 >> 8);
      --v36;
    }
    while ( v36 );
    v37 = v34 ^ v10;
    v38 = 4;
    do
    {
      v37 = dword_10060B5A0[(unsigned __int8)v37] ^ (v37 >> 8);
      --v38;
    }
    while ( v38 );
    v39 = v37 ^ v13;
    v40 = 4;
    do
    {
      v39 = dword_10060B5A0[(unsigned __int8)v39] ^ (v39 >> 8);
      --v40;
    }
    while ( v40 );
    v4 = v39 ^ v12;
    v41 = 4;
    do
    {
      v4 = dword_10060B5A0[(unsigned __int8)v4] ^ (v4 >> 8);
      --v41;
    }
    while ( v41 );
    _X13 = v14;
  }
  while ( _X13 != v3 )
  {
    v42 = *_X13++;
    v4 = dword_10060B5A0[(unsigned __int8)v4 ^ v42] ^ (v4 >> 8);
  }
  return ~v4;
}
