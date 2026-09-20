// _MMDB_lookup_sockaddr @ 0x100242b70
__int64 __usercall MMDB_lookup_sockaddr@<X0>(__int64 result@<X0>, __int64 a2@<X1>, int *a3@<X2>, __int64 a4@<X8>)
{
  __int64 v4; // x21
  int v6; // w9
  int v7; // w8
  int v8; // w9
  __int64 *v9; // x22
  int v10; // w10
  __int64 v11; // x24
  __int64 (__fastcall *v12)(); // x26
  __int64 v13; // x27
  unsigned __int16 v14; // w28
  unsigned __int16 v15; // w9
  int v16; // w23
  __int64 v17; // x8
  __int64 v18; // x19
  int v19; // w28
  bool v20; // vf
  char v21; // w10
  __int64 (*v22)(void); // x19
  __int64 v23; // x25
  int *v24; // [xsp+8h] [xbp-78h]
  __int64 (*v25)(void); // [xsp+10h] [xbp-70h]
  __int64 v26; // [xsp+18h] [xbp-68h] BYREF
  int v27; // [xsp+20h] [xbp-60h]
  int v28; // [xsp+24h] [xbp-5Ch]

  v4 = result;
  *(_OWORD *)a4 = 0u;
  *(_OWORD *)(a4 + 16) = 0u;
  *(_QWORD *)(a4 + 8) = result;
  v6 = *(unsigned __int16 *)(result + 86);
  v7 = *(unsigned __int8 *)(a2 + 1);
  if ( v6 == 4 )
  {
    if ( v7 == 30 )
    {
      v8 = 11;
      goto LABEL_42;
    }
    v9 = (__int64 *)(a2 + 4);
  }
  else if ( v7 == 30 )
  {
    v9 = (__int64 *)(a2 + 8);
  }
  else
  {
    v26 = 0;
    v10 = *(_DWORD *)(a2 + 4);
    v27 = 0;
    v28 = v10;
    v9 = &v26;
  }
  v11 = *(unsigned __int16 *)(result + 64);
  if ( (unsigned __int16)(v11 - 6) > 2u )
  {
    v8 = 6;
    goto LABEL_42;
  }
  LODWORD(result) = 0;
  v25 = off_10071ECB8[(unsigned __int16)(v11 - 6)];
  v12 = off_10071ECD0[(unsigned __int16)(v11 - 6)];
  v13 = qword_1005C95F8[(unsigned __int16)(v11 - 6)];
  v14 = *(_WORD *)(v4 + 66) - 1;
  if ( v6 != 6 )
  {
    v15 = *(_WORD *)(v4 + 66) - 1;
LABEL_17:
    v24 = a3;
    v18 = *(_QWORD *)(v4 + 24);
    v16 = v15;
    v19 = v14 - v15;
    do
    {
      result = v18 + (unsigned int)(result * v11);
      if ( (unsigned __int64)(result + v11) > *(_QWORD *)(v4 + 32) )
        break;
      if ( ((*((unsigned __int8 *)v9 + (v19 >> 3)) >> (~(_BYTE)v19 & 7)) & 1) != 0 )
      {
        result = ((__int64 (__fastcall *)(__int64))v12)(result + v13);
        if ( !(_DWORD)result )
          break;
      }
      else
      {
        result = v25();
        if ( !(_DWORD)result )
          break;
      }
      v17 = *(unsigned int *)(v4 + 80);
      if ( (unsigned int)v17 <= (unsigned int)result )
      {
        if ( (_DWORD)v17 == (_DWORD)result )
        {
          v21 = 0;
          LODWORD(v17) = result;
          a3 = v24;
          goto LABEL_39;
        }
        a3 = v24;
        if ( (unsigned __int64)(unsigned int)result - v17 < *(_QWORD *)(v4 + 40) )
          goto LABEL_38;
        goto LABEL_41;
      }
      ++v19;
      v20 = __OFSUB__(v16--, 1);
    }
    while ( v16 < 0 == v20 );
LABEL_26:
    v8 = 2;
    a3 = v24;
    goto LABEL_42;
  }
  v15 = *(_WORD *)(v4 + 66) - 1;
  if ( v7 != 2 )
    goto LABEL_17;
  result = *(unsigned int *)(v4 + 72);
  if ( !(_DWORD)result )
  {
    v24 = a3;
    v16 = 0;
    v22 = off_10071ECB8[(__int16)v11 - 6];
    v23 = *(_QWORD *)(v4 + 24);
    while ( 1 )
    {
      result = v23 + (unsigned int)(result * v11);
      if ( (unsigned __int64)(result + v11) > *(_QWORD *)(v4 + 32) )
        goto LABEL_26;
      result = v22();
      v17 = *(unsigned int *)(v4 + 80);
      if ( (unsigned int)result < (unsigned int)v17 && ++v16 != 96 )
        continue;
      *(_DWORD *)(v4 + 72) = result;
      *(_WORD *)(v4 + 68) = v16;
      a3 = v24;
      if ( (_DWORD)result )
        goto LABEL_13;
      goto LABEL_41;
    }
  }
  LOWORD(v16) = *(_WORD *)(v4 + 68);
  v17 = *(unsigned int *)(v4 + 80);
LABEL_13:
  if ( (unsigned int)v17 > (unsigned int)result )
  {
    v15 = v14 - v16;
    goto LABEL_17;
  }
  if ( (_DWORD)v17 == (_DWORD)result )
  {
    v21 = 0;
    result = v17;
  }
  else
  {
    if ( (unsigned int)result - (unsigned __int64)(unsigned int)v17 >= *(_QWORD *)(v4 + 40) )
    {
LABEL_41:
      v8 = 2;
      goto LABEL_42;
    }
LABEL_38:
    v21 = 1;
  }
LABEL_39:
  v8 = 0;
  *(_WORD *)(a4 + 24) = *(_WORD *)(v4 + 66) - v16;
  *(_DWORD *)(a4 + 16) = result - v17 - 16;
  *(_BYTE *)a4 = v21;
LABEL_42:
  *a3 = v8;
  return result;
}
