// _FSE_readNCount_bmi2 @ 0x1004cf950
unsigned __int64 __fastcall FSE_readNCount_bmi2(void *a1, _DWORD *a2, _DWORD *a3, _DWORD *a4, size_t a5)
{
  unsigned __int64 result; // x0
  __int64 v12; // x24
  unsigned int v13; // w10
  unsigned int v14; // w9
  unsigned int v15; // w0
  int v16; // w14
  signed int v17; // w8
  unsigned int v18; // w16
  unsigned __int64 v19; // x12
  unsigned __int64 v20; // x13
  int v21; // w17
  _DWORD *v22; // x10
  unsigned int v23; // w1
  int v24; // w2
  int v25; // w1
  int v26; // w17
  __int64 v27; // x0
  int v28; // w1
  unsigned int v29; // w2
  unsigned int v30; // w3
  int v31; // w0
  int v32; // w1
  int v33; // w0
  unsigned int v34; // w1
  int v35; // w1
  int v36; // w0
  bool v37; // w1
  unsigned int v38; // w14
  __int64 v39; // x0
  __int64 v40; // [xsp+0h] [xbp-40h] BYREF

  if ( a5 > 7 )
  {
    v12 = (unsigned int)(*a2 + 1);
    bzero(a1, 2 * v12);
    v13 = *a4 & 0xF;
    if ( v13 > 0xA )
      return -44;
    v14 = 0;
    v15 = *a4 >> 4;
    *a3 = v13 + 5;
    v16 = 32 << v13;
    v17 = (32 << v13) | 1;
    v18 = v13 + 6;
    v19 = (unsigned __int64)a4 + a5 - 7;
    v20 = (unsigned __int64)a4 + a5 - 4;
    v21 = 4;
    v22 = a4;
    while ( 1 )
    {
      v28 = 2 * v16 - 1;
      v29 = v28 - v17;
      v30 = v15 & (v16 - 1);
      v31 = v15 & v28;
      if ( v31 >= v16 )
        v32 = v28 - v17;
      else
        v32 = 0;
      v33 = v31 - v32;
      v34 = v18 - 1;
      if ( v30 < v29 )
        v33 = v30;
      else
        v34 = v18;
      v26 = v34 + v21;
      v35 = v33 - 1;
      if ( v33 <= 0 )
        v36 = v33 - 1;
      else
        v36 = 1 - v33;
      v17 += v36;
      *((_WORD *)a1 + v14++) = v35;
      v37 = v35 != 0;
      if ( v17 < v16 )
      {
        if ( v17 < 2 )
          break;
        v38 = __clz(v17);
        v18 = 32 - v38;
        v16 = 1 << (v38 ^ 0x1F);
      }
      if ( v14 >= (unsigned int)v12 )
        break;
      v39 = (__int64)v26 >> 3;
      if ( (unsigned __int64)v22 <= v19 || (unsigned __int64)v22 + v39 <= v20 )
      {
        v22 = (_DWORD *)((char *)v22 + v39);
        v21 = v26 & 7;
      }
      else
      {
        v21 = ((_BYTE)v26 + 8 * ((_BYTE)v22 - (_BYTE)v20)) & 0x1F;
        v22 = (_DWORD *)((char *)a4 + a5 - 4);
      }
      v15 = *v22 >> v21;
      if ( !v37 )
      {
        v23 = __clz(__rbit32(~v15 | 0x80000000));
        if ( v23 >= 0x18 )
        {
          do
          {
            if ( (unsigned __int64)v22 <= v19 )
            {
              v22 = (_DWORD *)((char *)v22 + 3);
            }
            else
            {
              v21 = ((_BYTE)v21 + 8 * ((_BYTE)v22 - (_BYTE)v19)) & 0x1F;
              v22 = (_DWORD *)((char *)a4 + a5 - 4);
            }
            v15 = *v22 >> v21;
            v23 = __clz(__rbit32(~v15 | 0x80000000));
            v14 += 36;
          }
          while ( v23 > 0x17 );
        }
        v24 = 3 * (v23 >> 1);
        v25 = v23 & 0x1E;
        v14 += v24 + ((v15 >> v25) & 3);
        v26 = v21 + v25 + 2;
        if ( v14 >= (unsigned int)v12 )
          break;
        v27 = (unsigned int)v26 >> 3;
        if ( (unsigned __int64)v22 <= v19 || (unsigned __int64)v22 + v27 <= v20 )
        {
          v22 = (_DWORD *)((char *)v22 + v27);
          v21 = v26 & 7;
        }
        else
        {
          v21 = ((_BYTE)v26 + 8 * ((_BYTE)v22 - (_BYTE)v20)) & 0x1F;
          v22 = (_DWORD *)((char *)a4 + a5 - 4);
        }
        v15 = *v22 >> v21;
      }
    }
    if ( v17 != 1 )
      return -20;
    if ( v14 > (unsigned int)v12 )
      return -48;
    if ( v26 <= 32 )
    {
      *a2 = v14 - 1;
      return (char *)v22 + ((v26 + 7) >> 3) - (char *)a4;
    }
    else
    {
      return -20;
    }
  }
  else
  {
    v40 = 0;
    memcpy(&v40, a4, a5);
    result = FSE_readNCount_bmi2(a1, a2, a3, &v40, 8);
    if ( result > a5 && result < 0xFFFFFFFFFFFFFF89LL )
      return -20;
  }
  return result;
}
