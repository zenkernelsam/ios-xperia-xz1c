// _HUF_readCTable @ 0x1004d2134
unsigned __int64 __fastcall HUF_readCTable(__int64 a1, _DWORD *a2, __int64 a3, __int64 a4, _DWORD *a5)
{
  unsigned __int64 result; // x0
  __int64 v9; // x10
  __int64 v10; // x8
  __int64 *v11; // x9
  __int64 v12; // x11
  int v13; // w13
  int v14; // w14
  unsigned __int8 *v15; // x12
  __int64 v16; // x13
  _QWORD *v17; // x14
  int v18; // t1
  unsigned __int8 v19; // w16
  unsigned __int8 v20; // w15
  __int64 v21; // x12
  unsigned __int8 *v22; // x13
  unsigned int v23; // t1
  _WORD *v24; // x11
  __int16 v25; // w12
  __int16 *v26; // x13
  __int16 v27; // t1
  __int64 v28; // x11
  __int64 v29; // x13
  __int64 v30; // x12
  __int64 v31; // [xsp+0h] [xbp-1A0h] BYREF
  __int64 v32; // [xsp+8h] [xbp-198h] BYREF
  __int64 v33; // [xsp+10h] [xbp-190h]
  __int64 v34; // [xsp+18h] [xbp-188h]
  int v35; // [xsp+20h] [xbp-180h]
  __int64 v36; // [xsp+28h] [xbp-178h] BYREF
  __int64 v37; // [xsp+30h] [xbp-170h]
  __int64 v38; // [xsp+38h] [xbp-168h]
  int v39; // [xsp+40h] [xbp-160h]
  _DWORD v40[13]; // [xsp+44h] [xbp-15Ch] BYREF
  _BYTE v41[256]; // [xsp+78h] [xbp-128h] BYREF

  v31 = 0;
  result = HUF_readStats((__int64)v41, 256, (__int64)v40, (__int64)&v31, (__int64)&v31 + 4, a3, a4);
  if ( result <= 0xFFFFFFFFFFFFFF88LL )
  {
    *a5 = v40[0] != 0;
    v9 = HIDWORD(v31);
    if ( HIDWORD(v31) <= 0xC )
    {
      v10 = (unsigned int)v31;
      if ( (unsigned int)v31 <= *a2 + 1 )
      {
        *a2 = v31 - 1;
        v11 = (__int64 *)(a1 + 8);
        *(_BYTE *)a1 = v9;
        *(_BYTE *)(a1 + 1) = v10 - 1;
        *(_DWORD *)(a1 + 2) = 0;
        *(_WORD *)(a1 + 6) = 0;
        if ( (_DWORD)v9 )
        {
          v12 = 0;
          v13 = 0;
          do
          {
            v14 = v40[v12 + 1] << v12;
            v40[v12 + 1] = v13;
            v13 += v14;
            ++v12;
          }
          while ( v9 != v12 );
        }
        if ( (_DWORD)v10 )
        {
          v15 = v41;
          v16 = v10;
          v17 = (_QWORD *)(a1 + 8);
          do
          {
            v18 = *v15++;
            v19 = v9 + 1 - v18;
            if ( v18 )
              v20 = v19;
            else
              v20 = 0;
            *v17++ = v20;
            --v16;
          }
          while ( v16 );
          v36 = 0;
          v37 = 0;
          v39 = 0;
          v38 = 0;
          v32 = 0;
          v33 = 0;
          v35 = 0;
          v21 = v10;
          v22 = (unsigned __int8 *)(a1 + 8);
          v34 = 0;
          do
          {
            v23 = *v22;
            v22 += 8;
            ++*((_WORD *)&v36 + v23);
            --v21;
          }
          while ( v21 );
        }
        else
        {
          v36 = 0;
          v37 = 0;
          v39 = 0;
          v38 = 0;
          v32 = 0;
          v33 = 0;
          v35 = 0;
          v34 = 0;
        }
        v24 = (_WORD *)&v32 + v9;
        v24[1] = 0;
        if ( (_DWORD)v9 )
        {
          v25 = 0;
          v26 = (__int16 *)&v36 + v9;
          do
          {
            *v24-- = v25;
            v27 = *v26--;
            v25 = (unsigned __int16)(v27 + v25) >> 1;
            LODWORD(v9) = v9 - 1;
          }
          while ( (_DWORD)v9 );
        }
        if ( (_DWORD)v10 )
        {
          do
          {
            v28 = *v11;
            v29 = (unsigned __int8)*v11;
            v30 = *((unsigned __int16 *)&v32 + v29);
            *((_WORD *)&v32 + v29) = v30 + 1;
            if ( v29 )
              *v11 = (v30 << -(char)v29) | v28;
            ++v11;
            --v10;
          }
          while ( v10 );
        }
      }
      else
      {
        return -48;
      }
    }
    else
    {
      return -44;
    }
  }
  return result;
}
